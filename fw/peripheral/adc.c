#include "adc.h"
#include "systick.h"
#include "stm32h5xx.h"
#include "util/util.h"

bool adc_init(void) {
    ADC1->CR &= ~ADC_CR_DEEPPWD; // bring out of deep power down
    ADC1->CR |= ADC_CR_ADVREGEN; // start up vreg

    set_field(&ADC12_COMMON->CCR, ADC_CCR_CKMODE, 0); // use ADC kernel clock (64 MHz)
    set_field(&ADC12_COMMON->CCR, ADC_CCR_PRESC, 0x1); // ADC kernel prescaler 2 (32 MHz)

    delay_ms(1); // wait for ADC vreg startup time
    ADC1->CR &= ~ADC_CR_ADCALDIF; // single ended calibration
    ADC1->CR |= ADC_CR_ADCAL; // start calibration
    while (ADC1->CR & ADC_CR_ADCAL);
    ADC1->ISR &= ~ADC_ISR_ADRDY; // clear ready bit
    ADC1->CR |= ADC_CR_ADEN; // enable ADC
    while (!(ADC1->ISR & ADC_ISR_ADRDY)); // wait for ADC ready

    set_field(&ADC1->SMPR1, ADC_SMPR1_SMP0, 0x1); // 6.5 clock cycle = 203ns, min is 165ns
    set_field(&ADC1->SQR1, ADC_SQR1_SQ1, 15); // channel 15, Vbat
    //set_field(&ADC1->SQR1, ADC_SQR1_SQ1, 1); // channel 1, PY1_V
    set_field(&ADC1->SQR1, ADC_SQR1_L, 0); // sequence length 1
    set_field(&ADC1->CFGR, ADC_CFGR_CONT, 0); // non-continuous conversion
    set_field(&ADC1->CFGR, ADC_CFGR_EXTEN, 0); // software-triggered conversion
    ADC1->DIFSEL = 0; // single-ended in all channels

    return true;
}

uint16_t adc_convert(void) {
    ADC1->CR |= ADC_CR_ADSTART;
    while (!(ADC1->ISR & ADC_ISR_EOC));
    return ADC1->DR;
}
