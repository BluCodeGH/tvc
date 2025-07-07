#include "cc1200.h"
#include "peripheral/gpio.h"
#include "util/assert.h"
#include "peripheral/spi.h"

uint8_t cc1200_command_strobe(cc1200_command_t command) {
    assert(command >= 0x30);
    assert(command <= 0x3D);
    uint8_t status;
    spi_rf_transact(1, (uint8_t *)&command, &status);
    return status;
}

uint8_t cc1200_reg_read(cc1200_reg_t address) {
    assert(address < 0x2F);
    uint8_t tx[2] = {0x80 | address, 0};
    uint8_t rx[2];
    spi_rf_transact(2, tx, rx);
    return rx[1];
}

bool cc1200_reg_write(cc1200_reg_t address, uint8_t val) {
    assert(address < 0x2F);
    uint8_t tx[2] = {0x00 | address, val};
    uint8_t rx[2];
    return spi_rf_transact(2, tx, rx);
}

bool cc1200_init(void) {
    gpio_set(GPIOH, 0, true);
    gpio_set_mode(GPIOH, 0, GPIO_MODE_OUTPUT);
    for(int i = 0; i < 100000; i++);
    // read status byte
    uint8_t res = cc1200_command_strobe(CC1200_SNOP);
    assert((res & 0xF0) == 0); // ready and IDLE
    // read non-zero register
    res = cc1200_reg_read(CC1200_IOCFG3);
    assert(res == 0x06);
    return true;
}
