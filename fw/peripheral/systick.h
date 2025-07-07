#pragma once
#include <stdbool.h>
#include <inttypes.h>

bool systick_init(void);
void SysTick_Handler(void);
void delay_ms(uint32_t milliseconds);
