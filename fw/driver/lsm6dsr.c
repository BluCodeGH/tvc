#include "lsm6dsr.h"
#include "peripheral/i2c.h"
#include "util/assert.h"

const uint8_t LSM6DSR_ADDR = 0x6A;

uint8_t lsm6dsr_read_reg(uint8_t reg) {
    i2c_sensor_transact(LSM6DSR_ADDR, I2C_WRITE_RESTART, 1, &reg);
    uint8_t res;
    i2c_sensor_transact(LSM6DSR_ADDR, I2C_READ_STOP, 1, &res);
    return res;
}

bool lsm6dsr_init(void) {
    uint8_t whoami = lsm6dsr_read_reg(LSM6DSR_WHO_AM_I);
    assert(whoami == 0x6B);
    return true;
}
