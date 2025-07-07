#include "i2c.h"
#include "gpio.h"
#include "util/util.h"
#include "util/assert.h"

bool i2c_init(void) {
    // 10 kHz I2C at 16 MHz kernel clock, from reference manual
    set_field(&I2C1->TIMINGR, I2C_TIMINGR_PRESC, 0x3);
    set_field(&I2C1->TIMINGR, I2C_TIMINGR_SCLDEL, 0x4);
    set_field(&I2C1->TIMINGR, I2C_TIMINGR_SDADEL, 0x2);
    set_field(&I2C1->TIMINGR, I2C_TIMINGR_SCLH, 0xC3);
    set_field(&I2C1->TIMINGR, I2C_TIMINGR_SCLL, 0xC7);
    I2C1->CR2 &= ~I2C_CR2_ADD10; // 7 bit addressing
    I2C1->CR1 |= I2C_CR1_PE;

    gpio_set_alternate(GPIOB, 6, 4);
    gpio_set_open_drain(GPIOB, 6, true);
    gpio_set_alternate(GPIOB, 7, 4);
    gpio_set_open_drain(GPIOB, 7, true);

    return true;
}

bool i2c_transact(I2C_TypeDef *i2c, uint8_t address, i2c_transaction_t type, size_t len, uint8_t *data) {
    assert(i2c);
    assert(address < 0x7F);
    assert(data);
    bool read = type == I2C_READ_STOP || type == I2C_READ_RESTART;
    bool autoend = type == I2C_WRITE_STOP || type == I2C_READ_STOP;
    set_field(&i2c->CR2, I2C_CR2_SADD, address << 1);
    set_field(&i2c->CR2, I2C_CR2_RD_WRN, read);
    set_field(&i2c->CR2, I2C_CR2_AUTOEND, autoend);
    set_field(&i2c->CR2, I2C_CR2_NBYTES, len);
    i2c->CR2 |= I2C_CR2_START;
    while (len) {
        if (read) {
            while (!(i2c->ISR & I2C_ISR_RXNE)); // wait for data byte
            *data = i2c->RXDR;
        } else {
            while (!(i2c->ISR & I2C_ISR_TXIS)); // wait to clock out data
            i2c->TXDR = *data;
        }
        data++;
        len--;
    }
    if (!autoend) {
        while (!(i2c->ISR & I2C_ISR_TC)); // wait for transaction to finish and stretch clock
    }
    return true;
}

bool i2c_sensor_transact(uint8_t address, i2c_transaction_t type, size_t len, uint8_t *data) {
    return i2c_transact(I2C1, address, type, len, data);
}
