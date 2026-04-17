#include <stdio.h>
#include <string.h>
#include <math.h>

/* ---------- FREERTOS ---------- */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

/* ---------- DRIVERS ---------- */
#include "driver/adc.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_rom_sys.h"

/* =========================================================
                    ADC DRIVER
========================================================= */

#define ADC_CH     ADC1_CHANNEL_5
#define ADC_ATT    ADC_ATTEN_DB_11
#define ADC_WID    ADC_WIDTH_BIT_12

#define VREF 3.3
#define RREF 100.0

void adc_driver_init()
{
    adc1_config_width(ADC_WID);
    adc1_config_channel_atten(ADC_CH, ADC_ATT);
}

float adc_get_voltage()
{
    int raw = adc1_get_raw(ADC_CH);
    return ((float)raw / 4095.0) * VREF;
}

float adc_get_temperature()
{
    float voltage = adc_get_voltage();
    float temp = voltage * 100;   // simple scaling (modify if needed)
    return temp;
}

/* =========================================================
                    GPIO DRIVER
========================================================= */

#define LED_PIN GPIO_NUM_2
#define BUTTON_PIN GPIO_NUM_0

static bool led_state = false;

/* Blink */
void gpio_led_blink(void *arg)
{
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    while (1)
    {
        gpio_set_level(LED_PIN, 1);
        printf("LED ON\n");
        vTaskDelay(pdMS_TO_TICKS(500));

        gpio_set_level(LED_PIN, 0);
        printf("LED OFF\n");
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/* Button Polling */
void gpio_button_polling(void *arg)
{
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    gpio_set_direction(BUTTON_PIN, GPIO_MODE_INPUT);
    gpio_pullup_en(BUTTON_PIN);

    while (1)
    {
        int state = gpio_get_level(BUTTON_PIN);

        gpio_set_level(LED_PIN, state == 0 ? 1 : 0);

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

/* ISR */
static void IRAM_ATTR button_isr_handler(void* arg)
{
    led_state = !led_state;
    gpio_set_level(LED_PIN, led_state);
}

void gpio_interrupt_init()
{
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    gpio_set_direction(BUTTON_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BUTTON_PIN, GPIO_PULLUP_ONLY);
    gpio_set_intr_type(BUTTON_PIN, GPIO_INTR_NEGEDGE);

    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_PIN, button_isr_handler, NULL);
}

/* =========================================================
                    RTOS TASKS
========================================================= */

QueueHandle_t data_queue;
SemaphoreHandle_t binary_semaphore;
SemaphoreHandle_t uart_mutex;

/* Week 8 Tasks */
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
        printf("Scheduler A Running\n");
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}

void task_scheduler_B(void *pvParameters)
{
    while(1)
    {
        printf("Scheduler B Running\n");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

/* Queue */
void queue_sender_task(void *pvParameters)
{
    int value = 0;

    while(1)
    {
        value++;
        xQueueSend(data_queue, &value, portMAX_DELAY);
        printf("Sent: %d\n", value);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void queue_receiver_task(void *pvParameters)
{
    int val;

    while(1)
    {
        if(xQueueReceive(data_queue, &val, portMAX_DELAY))
        {
            printf("Received: %d\n", val);
        }
    }
}

/* Semaphore */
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

void semaphore_giver(void *pvParameters)
{
    while(1)
    {
        xSemaphoreGive(binary_semaphore);
        printf("Semaphore Given\n");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

/* Mutex */
void mutex_task(void *pvParameters)
{
    while(1)
    {
        if(xSemaphoreTake(uart_mutex, portMAX_DELAY))
        {
            printf("Using UART\n");
            vTaskDelay(pdMS_TO_TICKS(500));
            xSemaphoreGive(uart_mutex);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* =========================================================
                    UART DRIVER
========================================================= */

#define UART_PORT UART_NUM_0
#define UART_TX_PIN 1
#define UART_RX_PIN 3
#define UART_BAUD_RATE 115200

#define PASSWORD "1234"
#define MAX_ATTEMPTS 3

static int is_authenticated = 0;
static int wrong_attempts = 0;

void uart_init_all()
{
    uart_config_t config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    };

    uart_driver_install(UART_PORT, 1024, 0, 0, NULL, 0);
    uart_param_config(UART_PORT, &config);
    uart_set_pin(UART_PORT, UART_TX_PIN, UART_RX_PIN,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
}

void uart_task(void *arg)
{
    uint8_t data[128];
    char cmd[20], pass[20];

    uart_write_bytes(UART_PORT, "\nEnter Password:\n> ", 20);

    while (1)
    {
        int len = uart_read_bytes(UART_PORT, data, sizeof(data)-1, pdMS_TO_TICKS(100));

        if (len > 0)
        {
            data[len] = '\0';

            if (!is_authenticated)
            {
                sscanf((char*)data, "%19s", pass);

                if (strcmp(pass, PASSWORD) == 0)
                {
                    is_authenticated = 1;
                    uart_write_bytes(UART_PORT, "Access Granted\n", 15);
                }
                else
                {
                    wrong_attempts++;
                    uart_write_bytes(UART_PORT, "Wrong Password\n", 15);

                    if (wrong_attempts >= MAX_ATTEMPTS)
                    {
                        vTaskDelay(pdMS_TO_TICKS(10000));
                        wrong_attempts = 0;
                    }
                }
            }
            else
            {
                int value;

                if (sscanf((char*)data, "%19s %d", cmd, &value) >= 1)
                {
                    if (strcmp(cmd, "LED") == 0)
                    {
                        gpio_set_level(LED_PIN, value);
                    }
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/* =========================================================
                    MAIN FUNCTION
========================================================= */

void app_main(void)
{
    /* Init */
    adc_driver_init();
    uart_init_all();
    gpio_interrupt_init();

    data_queue = xQueueCreate(5, sizeof(int));
    binary_semaphore = xSemaphoreCreateBinary();
    uart_mutex = xSemaphoreCreateMutex();

    /* Tasks */
    xTaskCreate(task_creation, "Task1", 2048, NULL, 1, NULL);
    xTaskCreate(task_scheduler_A, "TaskA", 2048, NULL, 1, NULL);
    xTaskCreate(task_scheduler_B, "TaskB", 2048, NULL, 1, NULL);

    xTaskCreate(queue_sender_task, "Sender", 2048, NULL, 1, NULL);
    xTaskCreate(queue_receiver_task, "Receiver", 2048, NULL, 1, NULL);

    xTaskCreate(semaphore_task, "SemTask", 2048, NULL, 1, NULL);
    xTaskCreate(semaphore_giver, "SemGive", 2048, NULL, 1, NULL);

    xTaskCreate(mutex_task, "Mutex", 2048, NULL, 1, NULL);

    xTaskCreate(uart_task, "UART", 4096, NULL, 1, NULL);

    // Optional GPIO task (choose one)
    xTaskCreate(gpio_led_blink, "LED Blink", 2048, NULL, 1, NULL);
    // xTaskCreate(gpio_button_polling, "Button", 2048, NULL, 1, NULL);
}