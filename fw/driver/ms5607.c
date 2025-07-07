#include "ms5607.h"
#include "peripheral/i2c.h"
#include "util/assert.h"

const uint8_t MS5607_ADDRESS = 0x77;

uint16_t ms5607_read_prom(uint8_t address) {
    assert(address <= 0x7);
    uint8_t command = 0xa0 | (address << 1);
    i2c_sensor_transact(MS5607_ADDRESS, I2C_WRITE_STOP, 1, &command);
    uint8_t res[2];
    i2c_sensor_transact(MS5607_ADDRESS, I2C_READ_STOP, 2, res);
    return ((uint16_t)res[0]) << 8 | res[1];
}

bool ms5607_init(void) {
    uint16_t C1 = ms5607_read_prom(1);
    assert(C1 > 0);
    assert(C1 < 0xFFFF);
    return true;
}
