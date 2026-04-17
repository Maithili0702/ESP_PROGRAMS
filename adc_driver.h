#ifndef ADC_DRIVER_H
#define ADC_DRIVER_H

#include "driver/adc.h"

// Function declarations
void adc_driver_init(adc1_channel_t channel,
                     adc_atten_t atten,
                     adc_bits_width_t width);

float adc_get_voltage(adc1_channel_t channel);
float adc_get_temperature(adc1_channel_t channel);

#endif
