#pragma once
#include <stdbool.h>
#include "stm32h5xx.h"

void gpio_set_alternate(GPIO_TypeDef *bank, uint8_t pin, uint8_t function);

typedef enum {
    GPIO_MODE_INPUT = 0,
    GPIO_MODE_OUTPUT = 1,
    GPIO_MODE_ALTERNATE = 2,
    GPIO_MODE_ANALOG = 3,
} gpio_mode_t;
void gpio_set_mode(GPIO_TypeDef *bank, uint8_t pin, gpio_mode_t mode);

typedef enum {
    GPIO_PULL_NONE = 0,
    GPIO_PULL_UP = 1,
    GPIO_PULL_DOWN = 2,
} gpio_pull_t;
void gpio_set_pull(GPIO_TypeDef *bank, uint8_t pin, gpio_pull_t pull);

void gpio_set_open_drain(GPIO_TypeDef *bank, uint8_t pin, bool open_drain);

void gpio_set(GPIO_TypeDef *bank, uint8_t pin, bool value);
void gpio_toggle(GPIO_TypeDef *bank, uint8_t pin);
bool gpio_get(GPIO_TypeDef *bank, uint8_t pin);
