#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

/* ---------- WEEK 8 VARIABLES ---------- */

void task_creation(void *pvParameters)
{
    while(1)
    {
        printf("Task Creation Running\n");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void task_scheduler_A(void *pvParameters)
{
    while(1)
    {
        printf("Scheduler Task A Running\n");
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}

void task_scheduler_B(void *pvParameters)
{
    while(1)
    {
        printf("Scheduler Task B Running\n");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void delay_task(void *pvParameters)
{
    while(1)
    {
        printf("Delay Task Executed\n");
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

void start_week8_tasks(void)
{
    xTaskCreate(task_creation, "TaskCreation", 2048, NULL, 1, NULL);
    xTaskCreate(task_scheduler_A, "SchedulerA", 2048, NULL, 2, NULL);
    xTaskCreate(task_scheduler_B, "SchedulerB", 2048, NULL, 2, NULL);
    xTaskCreate(delay_task, "DelayTask", 2048, NULL, 1, NULL);
}


/* ---------- WEEK 9 VARIABLES ---------- */

QueueHandle_t data_queue;
SemaphoreHandle_t binary_semaphore;
SemaphoreHandle_t uart_mutex;


/* Queue Sender Task */

void queue_sender_task(void *pvParameters)
{
    int value = 0;

    while(1)
    {
        value++;

        xQueueSend(data_queue, &value, portMAX_DELAY);

        printf("Queue Sent: %d\n", value);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}


/* Queue Receiver Task */

void queue_receiver_task(void *pvParameters)
{
    int received;

    while(1)
    {
        if(xQueueReceive(data_queue, &received, portMAX_DELAY))
        {
            printf("Queue Received: %d\n", received);
        }
    }
}


/* Semaphore Task */

void semaphore_task(void *pvParameters)
{
    while(1)
    {
        if(xSemaphoreTake(binary_semaphore, portMAX_DELAY))
        {
            printf("Semaphore Taken\n");
        }
    }
}


/* Semaphore Giver */

void semaphore_giver_task(void *pvParameters)
{
    while(1)
    {
        printf("Giving Semaphore\n");

        xSemaphoreGive(binary_semaphore);

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}


/* Mutex Example */

void mutex_task(void *pvParameters)
{
    while(1)
    {
        if(xSemaphoreTake(uart_mutex, portMAX_DELAY))
        {
            printf("Using Shared UART Resource\n");

            vTaskDelay(pdMS_TO_TICKS(500));

            xSemaphoreGive(uart_mutex);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}


void start_week9_tasks(void)
{
    data_queue = xQueueCreate(5, sizeof(int));

    binary_semaphore = xSemaphoreCreateBinary();

    uart_mutex = xSemaphoreCreateMutex();

    xTaskCreate(queue_sender_task, "QueueSender", 2048, NULL, 1, NULL);
    xTaskCreate(queue_receiver_task, "QueueReceiver", 2048, NULL, 1, NULL);

    xTaskCreate(semaphore_task, "SemaphoreTask", 2048, NULL, 1, NULL);
    xTaskCreate(semaphore_giver_task, "SemaphoreGiver", 2048, NULL, 1, NULL);

    xTaskCreate(mutex_task, "MutexTask", 2048, NULL, 1, NULL);
}