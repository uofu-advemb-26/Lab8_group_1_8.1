#include <can2040.h>
#include <hardware/regs/intctrl.h>
#include <stdio.h>
#include <pico/stdlib.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#define MAIN_TASK_PRIORITY      ( tskIDLE_PRIORITY + 1UL )
#define BLINK_TASK_PRIORITY     ( tskIDLE_PRIORITY + 2UL )
#define MAIN_TASK_STACK_SIZE configMINIMAL_STACK_SIZE
#define BLINK_TASK_STACK_SIZE configMINIMAL_STACK_SIZE
// 2562 not 2561, figure 1-2 3.3 mcu, can is on 5
static struct can2040 cbus;

// Sender doesn't need to receive; callback does nothing (still required by can2040)
static void can2040_cb(struct can2040 *cd, uint32_t notify, struct can2040_msg *msg)
{
}

static void PIOx_IRQHandler(void)
{
    can2040_pio_irq_handler(&cbus);
}

void canbus_setup(void)
{
    uint32_t pio_num = 0;
    uint32_t sys_clock = 125000000, bitrate = 500000;
    uint32_t gpio_rx = 4, gpio_tx = 5;

    // Setup canbus
    can2040_setup(&cbus, pio_num);
    can2040_callback_config(&cbus, can2040_cb);

    // Enable irqs
    irq_set_exclusive_handler(PIO0_IRQ_0, PIOx_IRQHandler);
    irq_set_priority(PIO0_IRQ_0, PICO_DEFAULT_IRQ_PRIORITY - 1);
    irq_set_enabled(PIO0_IRQ_0, 1);

    // Start canbus
    can2040_start(&cbus, sys_clock, bitrate, gpio_rx, gpio_tx);
}

void tx_task(void *p)
{
    
    struct can2040_msg tx = 
    {
    .id = 0x123,
    .dlc = 1,
    .data = {'a'}// 8 bytes of space, array of bytes or a 32 bit number
    };

    while(true){
        tx.data[0]++;
        can2040_transmit(&cbus, &tx);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

int main(){
    stdio_init_all();
    canbus_setup();

    xTaskCreate(tx_task, "tx_task",
                MAIN_TASK_STACK_SIZE, NULL, MAIN_TASK_PRIORITY, NULL);

    vTaskStartScheduler();
    return 0;
}