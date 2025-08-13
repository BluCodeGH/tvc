#include "systick.h"
#include "stm32h5xx.h"

bool systick_init(void) {
    uint32_t res = SysTick_Config(64 * 0x3E8); // 64 MHz HCLK
    return res == 0;
}

volatile uint32_t ticks;
void SysTick_Handler(void) {
    ticks++;
}

uint32_t uptime_ms() {
    return ticks;
}

void delay_ms(uint32_t milliseconds) {
    uint32_t start = ticks;
    uint32_t end = start + milliseconds;

    // handle overflow
    if (end < start) {
        while (ticks > start); // wait for ticks to wrap around to zero
    }

    while (ticks < end);
}
