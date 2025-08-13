#pragma once
#include <stdbool.h>
#include <inttypes.h>

bool systick_init(void);
void delay_ms(uint32_t milliseconds);
uint32_t uptime_ms();
