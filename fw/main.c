#include "driver/cc1200.h"
#include "driver/flash.h"
#include "driver/lsm6dsr.h"
#include "driver/ms5607.h"
#include "peripheral/adc.h"
#include "peripheral/gpio.h"
#include "peripheral/i2c.h"
#include "peripheral/spi.h"
#include "peripheral/rcc.h"
#include "peripheral/systick.h"
#include "peripheral/usb/usb.h"
#include "peripheral/usb/app_cdc_acm.h"
#include "util/assert.h"
#include "stm32h5xx.h"

void main(void) {
    print("power on, ONE\r\n");
    assert(rcc_init());
    assert(systick_init());
    __enable_irq();
    assert(usb_init());
    assert(adc_init());
    assert(spi_init());
    assert(cc1200_init());
    assert(flash_init());
    assert(i2c_init());
    assert(lsm6dsr_init());
    assert(ms5607_init());
    gpio_set(GPIOA, 10, true);
    gpio_set_mode(GPIOA, 10, GPIO_MODE_OUTPUT);
    while (1) {
        #if 0
        if (got_data) {
            gpio_set(GPIOA, 10, false);
            cc1200_tx();
            delay_ms(100);
            gpio_set(GPIOA, 10, true);
            delay_ms(100);
            got_data = false;
        }
        #else
        cc1200_rx();
        gpio_set(GPIOA, 10, false);
        delay_ms(100);
        gpio_set(GPIOA, 10, true);
        #endif
    }
}
