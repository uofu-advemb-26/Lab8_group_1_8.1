#include <can2040.h>
#include <hardware/regs/intctrl.h>
#include <stdio.h>
#include <pico/stdlib.h>
#include "FreeRTOS.h"
#include "task.h"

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
    xQueueSendToBack(messageBuffer, msg, ( TickType_t ) 100 );
// BaseType_t xQueueSendToBack
// (
//  QueueHandle_t xQueue,
//  const void * pvItemToQueue,
//  TickType_t xTicksToWait
// );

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

//  No loop in main_task. The task prints once and then exits. Wrap it in while (true)
void main_task(__unused void *params)
{
    while(True)
    {
        struct can2040_msg message;
        xQueueReceive(
            messageBuffer,
            &message,// void *pvBuffer, where we want it to go
            portMAX_DELAY
        );
        printf("Message has been recieved\n");
    }
}

int main()
{
    // Set up message length
    stdio_init_all();
    int messageLength = 100;
    int itemSize = sizeof(struct can2040_msg);
    canbus_setup();
    messageBuffer =  xQueueCreate(messageLength, itemSize);

    TaskHandle_t task;
    xTaskCreate(main_task, "main_task",
                MAIN_TASK_STACK_SIZE, NULL, MAIN_TASK_PRIORITY, &task);

    vTaskStartScheduler();
    return 0;
}