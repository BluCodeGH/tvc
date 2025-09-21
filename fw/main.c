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
#include "peripheral/usb/app_acm.h"
#include "telemetry.h"
#include "util/assert.h"
#include "stm32h5xx.h"
#include "util/util.h"

void main(void) {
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
    uint32_t last_led_time = uptime_ms();
    while (1) {
        cc1200_service();
        acm_service();
        telem_service();
        if (uptime_ms() - last_led_time > 300) {
            last_led_time = uptime_ms();
            gpio_toggle(GPIOA, 10);
            telem_uint32("uptime_ms", last_led_time);
        }
        delay_ms(1);
    }
}

void cc1200_app_rx(uint8_t len, uint8_t *buf) {
    telem_buf("msg", len, buf);
}

void acm_app_rx(size_t len, uint8_t *buf) {
    telem_buf("msg", len, buf);
    cc1200_tx(len, buf);
}
