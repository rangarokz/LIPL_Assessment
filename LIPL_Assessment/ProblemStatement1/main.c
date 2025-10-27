/*
 * Problemstatement1.c
 *
 * Created: 27-10-2025 08:36:43
 * Author : ypsri
 */ 

/* FreeRTOS example for ATmega328P(i have done this in this particular board)
   - ExampleTask1 sends a small message every 500 ms
   - ExampleTask2 receives and reacts (change priority / delete itself)
   
*/

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdint.h>
#include <stdio.h> /* printf used if available */

/* message structure */
typedef struct {
    uint8_t dataID;
    int32_t DataValue;
} Data_t;

/* simple global inputs (change in debugger to test) */
volatile uint8_t  G_DataID = 1;
volatile int32_t  G_DataValue = 0;

/* RTOS objects */
QueueHandle_t Queue1 = NULL;
TaskHandle_t TaskHandle_1 = NULL;
TaskHandle_t TaskHandle_2 = NULL;

/* ---- Simple printer (keeps code clear for beginners) ---- */
static void simple_print(uint8_t id, int32_t v)
{
    /* On real board replace with UART send. In simulator printf may not show. */
    printf("Got: id=%u val=%ld\n", (unsigned)id, (long)v);
}

/* ---- Producer task: sends one message every 500 ms ---- */
void ExampleTask1(void *pvParameters)
{
    (void) pvParameters;
    TickType_t lastWake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(500);

    for (;;) {
        Data_t msg;
        /* read simple globals to create a message */
        msg.dataID = G_DataID;
        msg.DataValue = G_DataValue;

        /* try to put message into queue (wait a bit if full) */
        xQueueSend(Queue1, &msg, pdMS_TO_TICKS(10));

        /* wait exactly 500 ms from previous wake time */
        vTaskDelayUntil(&lastWake, period);
    }
}


/* ---- Consumer task: takes message and does the requested actions ---- */
void ExampleTask2(void *pvParameters)
{   
    (void) pvParameters;
    Data_t recv;
	
	UBaseType_t currPrio = uxTaskPriorityGet(NULL);
	UBaseType_t initPriority = currPrio;  // remember original priority
        /* remember original priority */

    for (;;) {
        /* block forever until a message arrives */
        if (xQueueReceive(Queue1, &recv, portMAX_DELAY) == pdPASS) {
            /* show values (for demo) */
            simple_print(recv.dataID, recv.DataValue);

            /* Rules from the problem statement (kept simple) */
            if (recv.dataID == 0) {
                /* delete this task when id==0 */
                vTaskDelete(NULL);
            }

            /* dataValue rules */
            if (recv.DataValue == 0) {
                /* raise this task's priority by 2 */
                vTaskPrioritySet(NULL, initPriority + 2);
            } else if (recv.DataValue == 1) {
                /* restore priority */
                vTaskPrioritySet(NULL, initPriority);
            } else if (recv.DataValue == 2) {
                /* delete this task when value==2 */
                vTaskDelete(NULL);
            }
        }
    }
}

/* ---- main: create queue and tasks, start scheduler ---- */
int main(void)
{
    /* make a queue for 5 messages */
    Queue1 = xQueueCreate(5, sizeof(Data_t));
    if (Queue1 == NULL) {
        /* if queue creation fails, hang here so tester can see */
        for (;;) { }
    }

    /* create the producer and consumer tasks with simple stacks/priorities */
    xTaskCreate(ExampleTask1, "ExampleTask1", configMINIMAL_STACK_SIZE + 40,
                NULL, tskIDLE_PRIORITY + 2, &TaskHandle_1);

    xTaskCreate(ExampleTask2, "ExampleTask2", configMINIMAL_STACK_SIZE + 80,
                NULL, tskIDLE_PRIORITY + 1, &TaskHandle_2);

    /* start FreeRTOS scheduler */
    vTaskStartScheduler();

    /* if the scheduler returns, loop forever */
    for (;;) { }
}
