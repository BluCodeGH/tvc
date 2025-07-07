#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <memory.h>

bool i2c_init(void);

typedef enum {
    I2C_READ_RESTART,
    I2C_READ_STOP,
    I2C_WRITE_RESTART,
    I2C_WRITE_STOP,
} i2c_transaction_t;

bool i2c_sensor_transact(uint8_t address, i2c_transaction_t type, size_t len, uint8_t *data);
