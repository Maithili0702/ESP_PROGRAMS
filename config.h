#ifndef CONFIG_H
#define CONFIG_H


//gpio pin definations
#define LED_pin GPIO_NUM_4
#define BUTTON_PIN GPIO_NUM_37

//adc values definations
#define ADC_CH  ADC1_CHANNEL_5
#define ADC_ATT ADC_ATTEN_DB_11
#define ADC_WID ADC_WIDTH_BIT_12
#define VREF 3.3
#define RREF 100.0

// uart pin definitions
#define UART_PORT UART_NUM_0
#define UART_TX_PIN UART_PIN_NO_CHANGE
#define UART_RX_PIN UART_PIN_NO_CHANGE
#define UART_BAUD_RATE 115200

#endif