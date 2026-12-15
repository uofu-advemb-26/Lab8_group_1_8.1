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

QueueHandle_t messageBuffer;

// Send a pointer from callback config, which is in the canbus setup
static void can2040_cb(struct can2040 *cd, uint32_t notify, struct can2040_msg *msg)
{
    // Runs in interrupt context: only queue real received frames, use the ISR-safe call
    if (notify == CAN2040_NOTIFY_RX) {
        xQueueSendToBackFromISR(messageBuffer, msg, NULL);
    }
}

void rx_task(void *params)
{
    struct can2040_msg msg;
    while(true)
    {
        xQueueReceive(messageBuffer, &msg, portMAX_DELAY);
        printf("RX id=0x%03lx dlc=%lu data0=%u\n",
            msg.id, msg.dlc, msg.data[0]);
    }
}

#define BABBLE_DELAY_US 0   //weraise this to slow the babbler down
void send_task(void *params)
{
    struct can2040_msg tx = { .dlc = 1 };
#ifdef BABBLER
    tx.id = 0x001;                       // high priority, nonstop
#else
    tx.id = 0x7FF;                       // low priority, periodic
#endif
    while(true)
    {
        tx.data[0]++;
        int rc = can2040_transmit(&cbus, &tx);
#ifdef BABBLER
        if (rc < 0) taskYIELD();
        busy_wait_us(BABBLE_DELAY_US);
#else
        vTaskDelay(pdMS_TO_TICKS(100));
#endif
    }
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


int main()
{
    // Set up message length
    stdio_init_all();
    int messageLength = 100;
    int itemSize = sizeof(struct can2040_msg);
    // Queue has to be created before the setup
    messageBuffer =  xQueueCreate(messageLength, itemSize);
    
    canbus_setup();

    xTaskCreate(send_task, "send_task",
                MAIN_TASK_STACK_SIZE, NULL, MAIN_TASK_PRIORITY, NULL);

    TaskHandle_t task;
    xTaskCreate(rx_task, "rx_task",
                MAIN_TASK_STACK_SIZE, NULL, MAIN_TASK_PRIORITY, &task);
    

    vTaskStartScheduler();
    return 0;
}