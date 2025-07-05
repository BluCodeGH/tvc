#include "cc1200.h"
#include "util/assert.h"
#include "peripheral/spi.h"

uint8_t cc1200_command_strobe(cc1200_command_t command) {
    uint8_t status;
    spi_rf_transact(1, (uint8_t *)&command, &status);
    return status;
}

uint8_t cc1200_reg_read(cc1200_reg_t address) {
    uint8_t tx[2] = {address, 0};
    uint8_t rx[2];
    spi_rf_transact(1, tx, rx);
    return rx[1];
}

bool cc1200_reg_write(cc1200_reg_t address, uint8_t val) {
    uint8_t tx[2] = {address, val};
    uint8_t rx[2];
    return spi_rf_transact(1, tx, rx);
}

bool cc1200_init(void) {
    uint8_t status = cc1200_command_strobe(CC1200_SNOP);
    assert((status & 0xF0) == 0); // ready and IDLE
    return true;
}
