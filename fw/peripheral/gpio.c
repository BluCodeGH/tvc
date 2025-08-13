#include "gpio.h"
#include "util/util.h"
#include "util/assert.h"

void gpio_set_alternate(GPIO_TypeDef *bank, uint8_t pin, uint8_t function) {
    assert(bank);
    assert(pin <= 15);
    uint32_t offset = (pin % 8) * 4;
    set_field(&bank->AFR[pin / 8], 0xF << offset, function);
    gpio_set_mode(bank, pin, GPIO_MODE_ALTERNATE);
}

void gpio_set_mode(GPIO_TypeDef *bank, uint8_t pin, gpio_mode_t mode) {
    assert(bank);
    assert(pin <= 15);
    uint32_t offset = pin * 2;
    set_field(&bank->MODER, 0x3 << offset, mode);
}

void gpio_set_pull(GPIO_TypeDef *bank, uint8_t pin, gpio_pull_t pull) {
    assert(bank);
    assert(pin <= 15);
    uint32_t offset = pin * 2;
    set_field(&bank->PUPDR, 0x3 << offset, pull);
}

void gpio_set_open_drain(GPIO_TypeDef *bank, uint8_t pin, bool open_drain) {
    assert(bank);
    assert(pin <= 15);
    set_field(&bank->OTYPER, 0x1 << pin, open_drain);
}

void gpio_set(GPIO_TypeDef *bank, uint8_t pin, bool value) {
    assert(bank);
    assert(pin <= 15);
    set_field(&bank->ODR, 0x1 << pin, value);
}

void gpio_toggle(GPIO_TypeDef *bank, uint8_t pin) {
    assert(bank);
    assert(pin <= 15);
    bool value = get_field(bank->ODR, 0x1 << pin);
    set_field(&bank->ODR, 0x1 << pin, !value);
}

bool gpio_get(GPIO_TypeDef *bank, uint8_t pin) {
    assert(bank);
    assert(pin <= 15);
    return get_field(bank->IDR, 0x1 << pin);
}
