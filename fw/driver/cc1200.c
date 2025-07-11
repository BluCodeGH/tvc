#include "cc1200.h"
#include "peripheral/gpio.h"
#include "peripheral/systick.h"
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

void cc1200_tx(void) {
    cc1200_command_strobe(CC1200_SFTX);
    char *msg = "WRRTMCWRRTMCWRRTMCWRRTMCWRRTMCWRRTMCWRRTMCWRRTMC";
    cc1200_reg_write(CC1200_FIFO, 6*8);
    while (*msg) {
        cc1200_reg_write(CC1200_FIFO, *msg);
        msg++;
    }
    cc1200_command_strobe(CC1200_STX);
    while (1) {
        delay_ms(1);
        uint8_t status = cc1200_command_strobe(CC1200_SNOP);
        if ((status & 0x70) == 0) { // gone back to IDLE state
            break;
        }
    }
}

void cc1200_rx(void) {
    uint8_t buf[64];
    cc1200_command_strobe(CC1200_SRX);
    while (1) {
        delay_ms(1);
        uint8_t rxbytes = cc1200_reg_extended_read(CC1200_NUM_RXBYTES);
        if (rxbytes > 0) break;
        uint8_t status = cc1200_command_strobe(CC1200_SNOP);
        if ((status & 0x70) == 0) { // gone back to IDLE state
            cc1200_command_strobe(CC1200_SRX);
        }
    }
    delay_ms(10);
    uint8_t rxbytes = cc1200_reg_extended_read(CC1200_NUM_RXBYTES);
    uint8_t len = cc1200_reg_read(CC1200_FIFO);
    for (uint8_t i = 0; i < len; i++) {
        buf[i] = cc1200_reg_read(CC1200_FIFO);
    }
    __BKPT();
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

cc1200_reg_write(CC1200_IOCFG2,0x06);        //GPIO2 IO Pin Configuration
cc1200_reg_write(CC1200_SYNC_CFG1,0xA9);     //Sync Word Detection Configuration Reg. 1
cc1200_reg_write(CC1200_MODCFG_DEV_E,0x0B);  //Modulation Format and Frequency Deviation Configur..
cc1200_reg_write(CC1200_PREAMBLE_CFG0,0x8A); //Preamble Detection Configuration Reg. 0
cc1200_reg_write(CC1200_IQIC,0xC8);          //Digital Image Channel Compensation Configuration
cc1200_reg_write(CC1200_CHAN_BW,0x10);       //Channel Filter Configuration
cc1200_reg_write(CC1200_MDMCFG1,0x42);       //General Modem Parameter Configuration Reg. 1
cc1200_reg_write(CC1200_MDMCFG0,0x05);       //General Modem Parameter Configuration Reg. 0
cc1200_reg_write(CC1200_SYMBOL_RATE2,0x8F);  //Symbol Rate Configuration Exponent and Mantissa [1..
cc1200_reg_write(CC1200_SYMBOL_RATE1,0x75);  //Symbol Rate Configuration Mantissa [15:8]
cc1200_reg_write(CC1200_SYMBOL_RATE0,0x10);  //Symbol Rate Configuration Mantissa [7:0]
cc1200_reg_write(CC1200_AGC_REF,0x27);       //AGC Reference Level Configuration
cc1200_reg_write(CC1200_AGC_CS_THR,0x01);    //Carrier Sense Threshold Configuration
cc1200_reg_write(CC1200_AGC_CFG1,0x11);      //Automatic Gain Control Configuration Reg. 1
cc1200_reg_write(CC1200_AGC_CFG0,0x94);      //Automatic Gain Control Configuration Reg. 0
cc1200_reg_write(CC1200_FIFO_CFG,0x00);      //FIFO Configuration
cc1200_reg_write(CC1200_FS_CFG,0x12);        //Frequency Synthesizer Configuration
cc1200_reg_write(CC1200_PKT_CFG2,0x00);      //Packet Configuration Reg. 2
cc1200_reg_write(CC1200_PKT_CFG0,0x20);      //Packet Configuration Reg. 0
cc1200_reg_write(CC1200_PA_CFG1,0x76);       //Power Amplifier Configuration Reg. 1
cc1200_reg_write(CC1200_PKT_LEN,0xFF);       //Packet Length Configuration
cc1200_reg_extended_write(CC1200_IF_MIX_CFG,0x1C);    //IF Mix Configuration
cc1200_reg_extended_write(CC1200_TOC_CFG,0x03);       //Timing Offset Correction Configuration
cc1200_reg_extended_write(CC1200_MDMCFG2,0x02);       //General Modem Parameter Configuration Reg. 2
cc1200_reg_extended_write(CC1200_FREQ2,0x5C);         //Frequency Configuration [23:16]
cc1200_reg_extended_write(CC1200_FREQ1,0x0F);         //Frequency Configuration [15:8]
cc1200_reg_extended_write(CC1200_FREQ0,0x5C);         //Frequency Configuration [7:0]
cc1200_reg_extended_write(CC1200_IF_ADC1,0xEE);       //Analog to Digital Converter Configuration Reg. 1
cc1200_reg_extended_write(CC1200_IF_ADC0,0x10);       //Analog to Digital Converter Configuration Reg. 0
cc1200_reg_extended_write(CC1200_FS_DIG1,0x04);       //Frequency Synthesizer Digital Reg. 1
cc1200_reg_extended_write(CC1200_FS_DIG0,0x55);       //Frequency Synthesizer Digital Reg. 0
cc1200_reg_extended_write(CC1200_FS_CAL1,0x40);       //Frequency Synthesizer Calibration Reg. 1
cc1200_reg_extended_write(CC1200_FS_CAL0,0x0E);       //Frequency Synthesizer Calibration Reg. 0
cc1200_reg_extended_write(CC1200_FS_DIVTWO,0x03);     //Frequency Synthesizer Divide by 2
cc1200_reg_extended_write(CC1200_FS_DSM0,0x33);       //FS Digital Synthesizer Module Configuration Reg. 0
cc1200_reg_extended_write(CC1200_FS_DVC0,0x17);       //Frequency Synthesizer Divider Chain Configuration ..
cc1200_reg_extended_write(CC1200_FS_PFD,0x00);        //Frequency Synthesizer Phase Frequency Detector Con..
cc1200_reg_extended_write(CC1200_FS_PRE,0x6E);        //Frequency Synthesizer Prescaler Configuration
cc1200_reg_extended_write(CC1200_FS_REG_DIV_CML,0x1C);//Frequency Synthesizer Divider Regulator Configurat..
cc1200_reg_extended_write(CC1200_FS_SPARE,0xAC);      //Frequency Synthesizer Spare
cc1200_reg_extended_write(CC1200_FS_VCO0,0xB5);       //FS Voltage Controlled Oscillator Configuration Reg..
cc1200_reg_extended_write(CC1200_IFAMP,0x09);         //Intermediate Frequency Amplifier Configuration
cc1200_reg_extended_write(CC1200_XOSC5,0x0E);         //Crystal Oscillator Configuration Reg. 5
cc1200_reg_extended_write(CC1200_XOSC1,0x03);         //Crystal Oscillator Configuration Reg. 1

    return true;
}
