#include "cc1200.h"
#include "peripheral/gpio.h"
#include "peripheral/systick.h"
#include "telemetry.h"
#include "util/assert.h"
#include "peripheral/spi.h"

#define CC1200_RXONLY

struct {
    uint32_t last_rx_time;
    uint32_t rx_count;
    uint32_t tx_count;
    uint32_t rx_err_count;
    uint32_t tx_err_count;
    uint32_t idle_count;
} cc1200_state = {0};

uint8_t cc1200_command_strobe(cc1200_command_t command) {
    assert(command >= 0x30);
    assert(command <= 0x3D);
    uint8_t status;
    spi_rf_transact(1, (uint8_t *)&command, &status);
    return status;
}

cc1200_state_t cc1200_get_state(void) {
    uint8_t status = cc1200_command_strobe(CC1200_SNOP);
    return (status & 0x70) >> 4;
}

uint8_t cc1200_reg_read(cc1200_reg_t address) {
    assert(address < 0x2F || address == CC1200_FIFO);
    uint8_t tx[2] = {0x80 | address, 0};
    uint8_t rx[2];
    spi_rf_transact(2, tx, rx);
    return rx[1];
}

uint8_t cc1200_reg_extended_read(cc1200_reg_extended_t address) {
    uint8_t tx[3] = {0x80 | CC1200_EXTENDED_ADDRESS, address, 0};
    uint8_t rx[3];
    spi_rf_transact(3, tx, rx);
    return rx[2];
}

bool cc1200_reg_write(cc1200_reg_t address, uint8_t val) {
    assert(address < 0x2F || address == CC1200_FIFO);
    uint8_t tx[2] = {0x00 | address, val};
    uint8_t rx[2];
    return spi_rf_transact(2, tx, rx);
}

bool cc1200_reg_extended_write(cc1200_reg_extended_t address, uint8_t val) {
    uint8_t tx[3] = {0x00 | CC1200_EXTENDED_ADDRESS, address, val};
    uint8_t rx[3];
    return spi_rf_transact(3, tx, rx);
}

bool cc1200_fifo_read(uint8_t size, packet_t *dest) {
    uint8_t fifo_size = cc1200_reg_extended_read(CC1200_NUM_RXBYTES);
    if (fifo_size < size) {
        return fase;
    }

    uint8_t tx[size + 1];
    tx[0] = 0xC0 | CC1200_FIFO;
    for (uint8_t i = 1; i < size + 1; i++) {
        tx[i] = 0;
    }
    uint8_t rx[size + 1];
    bool res = spi_rf_transact(size + 1, tx, rx);
    for (uint8_t i = 0; i < size; i++) {
        dest->data[i] = rx[i + 1];
    }
    dest->len = size;
    return res;
}

bool cc1200_fifo_write(const packet_t *pkt) {
    uint8_t fifo_size = 128 - cc1200_reg_extended_read(CC1200_NUM_TXBYTES);
    if (fifo_size < pkt->len) {
        return false;
    }

    uint8_t tx[pkt->len + 1];
    tx[0] = 0x40 | CC1200_FIFO;
    for (uint8_t i = 0; i < pkt->len; i++) {
        tx[i + 1] = pkt->data[i];
    }
    uint8_t rx[pkt->len + 1];
    return spi_rf_transact(pkt->len + 1, tx, rx);
}

void cc1200_tx(const packet_t *pkt) {
    assert(pkt->len < 128);
#ifndef CC1200_RXONLY
    assert(cc1200_reg_write(CC1200_FIFO, pkt->len));
    assert(cc1200_fifo_write(pkt));
    cc1200_command_strobe(CC1200_STX);
    telem_uint32("cc1200.tx_count", ++cc1200_state.tx_count);
#endif
}

void cc1200_service(void) {
    bool received_pkt = gpio_get(GPIOC, 13);
    if (received_pkt) {
        packet_t pkt;
        uint8_t len = cc1200_reg_read(CC1200_FIFO);
        if (len > 128) {
            cc1200_command_strobe(CC1200_SFRX);
            return;
        }
        // + 2 for the extra RSSI and LQI
        if (!cc1200_fifo_read(len + 2, &pkt)) {
            cc1200_command_strobe(CC1200_SFRX);
            return;
        }
        pkt.len -= 2;
        cc1200_state.last_rx_time = uptime_ms();
        telem_uint8("cc1200.rssi", pkt.data[pkt.len]);
        telem_uint8("cc1200.lqi", pkt.data[pkt.len + 1] & 0x7F);
        telem_uint32("cc1200.rx_count", ++cc1200_state.rx_count);
        cc1200_app_rx(&pkt);
    }
    if (uptime_ms() - cc1200_state.last_rx_time > 1000) {
        // it's been a while since we saw anything, what's up?
        cc1200_state.last_rx_time = uptime_ms();
        cc1200_state_t state = cc1200_get_state();
        if (state == CC1200_STATE_IDLE) {
            cc1200_command_strobe(CC1200_SRX);
            telem_uint32("cc1200.idle_count", ++cc1200_state.idle_count);
        } else if (state == CC1200_STATE_RX_ERR) {
            cc1200_command_strobe(CC1200_SFRX);
            cc1200_command_strobe(CC1200_SRX);
            telem_uint32("cc1200.rx_err_count", ++cc1200_state.rx_err_count);
        } else if (state == CC1200_STATE_TX_ERR) {
            cc1200_command_strobe(CC1200_SFTX);
            cc1200_command_strobe(CC1200_SRX);
            telem_uint32("cc1200.tx_err_count", ++cc1200_state.tx_err_count);
        }
    }
}

bool cc1200_init(void) {
    gpio_set_mode(GPIOC, 13, GPIO_MODE_INPUT);
    gpio_set_mode(GPIOC, 14, GPIO_MODE_INPUT);
    gpio_set_mode(GPIOC, 15, GPIO_MODE_INPUT);
    gpio_set(GPIOH, 0, true);
    gpio_set_mode(GPIOH, 0, GPIO_MODE_OUTPUT);

    delay_ms(10);
    cc1200_command_strobe(CC1200_SRES); // reset chip
    delay_ms(10);

    // read status byte
    uint8_t res = cc1200_command_strobe(CC1200_SNOP);
    assert((res & 0xF0) == 0); // ready and IDLE
    // read non-zero register
    res = cc1200_reg_read(CC1200_IOCFG3);
    assert(res == 0x06);

    cc1200_reg_write(CC1200_IOCFG0,0x01); // GPIO0->RXFIFO_THR_PKT
    cc1200_reg_write(CC1200_SYNC_CFG1,0xA9);
    cc1200_reg_write(CC1200_MODCFG_DEV_E,0x0B);
    cc1200_reg_write(CC1200_PREAMBLE_CFG0,0x8A);
    cc1200_reg_write(CC1200_IQIC,0xC8);
    cc1200_reg_write(CC1200_CHAN_BW,0x10);
    cc1200_reg_write(CC1200_MDMCFG1,0x42);
    cc1200_reg_write(CC1200_MDMCFG0,0x05);
    cc1200_reg_write(CC1200_SYMBOL_RATE2,0x8F);
    cc1200_reg_write(CC1200_SYMBOL_RATE1,0x75);
    cc1200_reg_write(CC1200_SYMBOL_RATE0,0x10);
    cc1200_reg_write(CC1200_AGC_REF,0x27);
    cc1200_reg_write(CC1200_AGC_CS_THR,0x01);
    cc1200_reg_write(CC1200_AGC_CFG1,0x11);
    cc1200_reg_write(CC1200_AGC_CFG0,0x94);
    cc1200_reg_write(CC1200_FIFO_CFG,0xFF);
    cc1200_reg_write(CC1200_FS_CFG,0x12);
    cc1200_reg_write(CC1200_PKT_CFG2,0x00);
    cc1200_reg_write(CC1200_PKT_CFG0,0x20);
    cc1200_reg_write(CC1200_RFEND_CFG1, 0x3F); // RXOFF_MODE = RX
    cc1200_reg_write(CC1200_RFEND_CFG0, 0x30); // TXOFF_MODE = RX
    cc1200_reg_write(CC1200_PA_CFG1,0x46); // PA_POWER_RAMP = 6 (-14.5 dB)
    cc1200_reg_write(CC1200_PKT_LEN,0xFF); // Maximum packet length 256
    cc1200_reg_extended_write(CC1200_IF_MIX_CFG,0x1C);
    cc1200_reg_extended_write(CC1200_TOC_CFG,0x03);
    cc1200_reg_extended_write(CC1200_MDMCFG2,0x02);
    cc1200_reg_extended_write(CC1200_FREQ2,0x5C);
    cc1200_reg_extended_write(CC1200_FREQ1,0x0F);
    cc1200_reg_extended_write(CC1200_FREQ0,0x5C);
    cc1200_reg_extended_write(CC1200_IF_ADC1,0xEE);
    cc1200_reg_extended_write(CC1200_IF_ADC0,0x10);
    cc1200_reg_extended_write(CC1200_FS_DIG1,0x04);
    cc1200_reg_extended_write(CC1200_FS_DIG0,0x55);
    cc1200_reg_extended_write(CC1200_FS_CAL1,0x40);
    cc1200_reg_extended_write(CC1200_FS_CAL0,0x0E);
    cc1200_reg_extended_write(CC1200_FS_DIVTWO,0x03);
    cc1200_reg_extended_write(CC1200_FS_DSM0,0x33);
    cc1200_reg_extended_write(CC1200_FS_DVC0,0x17);
    cc1200_reg_extended_write(CC1200_FS_PFD,0x00);
    cc1200_reg_extended_write(CC1200_FS_PRE,0x6E);
    cc1200_reg_extended_write(CC1200_FS_REG_DIV_CML,0x1C);
    cc1200_reg_extended_write(CC1200_FS_SPARE,0xAC);
    cc1200_reg_extended_write(CC1200_FS_VCO0,0xB5);
    cc1200_reg_extended_write(CC1200_IFAMP,0x09);
    cc1200_reg_extended_write(CC1200_XOSC5,0x0E);
    cc1200_reg_extended_write(CC1200_XOSC1,0x03);

    // start receiving
    cc1200_command_strobe(CC1200_SRX);

    return true;
}
