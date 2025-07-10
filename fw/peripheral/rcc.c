#include "rcc.h"
#include "stm32h5xx.h"
#include "util/util.h"

bool rcc_init(void) {
    RCC->CR |= RCC_CR_HSI48ON;
    while (!(RCC->CR & RCC_CR_HSI48RDY)); // wait for HSI48 to stabilize

    set_field(&RCC->CCIPR5, RCC_CCIPR5_CKERPSEL, 0x0); // use HSI as per_ck
    set_field(&RCC->CCIPR3, RCC_CCIPR3_SPI1SEL, 0x4); // use per_ck as SPI1 kernel clock
    set_field(&RCC->CCIPR3, RCC_CCIPR3_SPI3SEL, 0x4); // use per_ck as SPI3 kernel clock

    set_field(&RCC->CFGR2, RCC_CFGR2_PPRE1, 0x5); // set rcc_pclk1 (16 MHz) = rcc_hclk (64 MHz) / 4
    set_field(&RCC->CCIPR4, RCC_CCIPR4_I2C1SEL, 0x0); // use rcc_pclk1 as I2C1 kernel clock

    set_field(&RCC->CCIPR4, RCC_CCIPR4_USBSEL, 0x3); // use hsi48 as USB clock
    set_field(&RCC->CCIPR5, RCC_CCIPR5_ADCDACSEL, 0x0); // use rcc_hclk as ADC kernel clock

    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN;
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOHEN;
    RCC->AHB2ENR |= RCC_AHB2ENR_ADCEN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    RCC->APB2ENR |= RCC_APB2ENR_USBEN;
    RCC->APB1LENR |= RCC_APB1LENR_I2C1EN;
    RCC->APB1LENR |= RCC_APB1LENR_SPI3EN;

    return true;
}
