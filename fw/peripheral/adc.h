#pragma once
#include <stdbool.h>
#include <inttypes.h>

bool adc_init(void);
uint16_t adc_convert(void);
