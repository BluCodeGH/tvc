#include "util/assert.h"
#include "peripheral/spi.h"
#include "peripheral/rcc.h"
#include "driver/cc1200.h"
#include "stm32h5xx.h"
#include "util/util.h"

void main(void) {
    rcc_init();
    set_field(&GPIOA->MODER, GPIO_MODER_MODE10, 0x1);
    while (1) {
        GPIOA->ODR ^= (1 << 10);
        for (uint32_t i = 0; i < 1000000; i++);
    }
    assert(spi_init());
    assert(cc1200_init());
    while (1);
}
