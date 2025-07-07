#include "spi.h"
#include "stm32h5xx.h"
#include "gpio.h"
#include "util/util.h"
#include "util/assert.h"

bool spi_init(void) {
    set_field(&SPI1->CFG1, SPI_CFG1_MBR, 0x7); // baud rate prescaler = master clock / 256
    set_field(&SPI1->CFG1, SPI_CFG1_FTHLV, 0x0); // FIFO threshold = 1 data
    set_field(&SPI1->CFG2, SPI_CFG2_AFCNTR, 1); // Always control associated GPIOs
    set_field(&SPI1->CFG2, SPI_CFG2_SSOE, 1); // Enable NSS output
    set_field(&SPI1->CFG2, SPI_CFG2_MASTER, 1); // Master mode
    set_field(&SPI1->CFG2, SPI_CFG2_MIDI, 1); // Inter-data idleness = 1 clock cycle
    set_field(&SPI1->CFG2, SPI_CFG2_MSSI, 1); // NSS idleness = 1 clock cycle
    set_field(&SPI1->CFG2, SPI_CFG2_LSBFRST, 0); // MSB first

    set_field(&SPI3->CFG1, SPI_CFG1_MBR, 0x7); // baud rate prescaler = master clock / 256
    set_field(&SPI3->CFG1, SPI_CFG1_FTHLV, 0x0); // FIFO threshold = 1 data
    set_field(&SPI3->CFG2, SPI_CFG2_AFCNTR, 1); // Always control associated GPIOs
    set_field(&SPI3->CFG2, SPI_CFG2_SSOE, 1); // Enable NSS output
    set_field(&SPI3->CFG2, SPI_CFG2_MASTER, 1); // Master mode
    set_field(&SPI3->CFG2, SPI_CFG2_MIDI, 1); // Inter-data idleness = 1 clock cycle
    set_field(&SPI3->CFG2, SPI_CFG2_MSSI, 1); // NSS idleness = 1 clock cycle
    set_field(&SPI3->CFG2, SPI_CFG2_LSBFRST, 0); // MSB first

    gpio_set_alternate(GPIOA, 4, 5); // SPI1 NSS
    gpio_set_alternate(GPIOA, 5, 5); // SPI1 SCK
    gpio_set_alternate(GPIOA, 6, 5); // SPI1 MISO
    gpio_set_alternate(GPIOA, 7, 5); // SPI1 MOSI

    gpio_set_pull(GPIOA, 15, GPIO_PULL_NONE);
    gpio_set_alternate(GPIOA, 15, 6); // SPI3 NSS
    gpio_set_alternate(GPIOB, 3, 6); // SPI3 SCK
    gpio_set_pull(GPIOB, 4, GPIO_PULL_NONE);
    gpio_set_alternate(GPIOB, 4, 6); // SPI3 MISO
    gpio_set_alternate(GPIOB, 5, 7); // SPI3 MOSI

    return true;
}

bool spi_transact(SPI_TypeDef *spi, size_t len, uint8_t *send, uint8_t *recv) {
    assert(spi);
    assert(send);
    assert(recv);
    set_field(&spi->CR2, SPI_CR2_TSIZE, len);
    set_field(&spi->CR1, SPI_CR1_SPE, 1); // Enable peripheral
    set_field(&spi->CR1, SPI_CR1_CSTART, 1); // Start transaction
    while (len) {
        *(volatile uint8_t *)&spi->TXDR = *send;
        send += 1;
        len -= 1;
        while (!(spi->SR & SPI_SR_RXP));
        *recv = *((volatile uint8_t *)&spi->RXDR);
        recv += 1;
    }
    set_field(&spi->CR1, SPI_CR1_SPE, 0); // Disable peripheral
    spi->IFCR |= SPI_IFCR_TXTFC;
    return true;
}

bool spi_rf_transact(size_t len, uint8_t *send, uint8_t *recv) {
    return spi_transact(SPI3, len, send, recv);
}

bool spi_flash_transact(size_t len, uint8_t *send, uint8_t *recv) {
    return spi_transact(SPI1, len, send, recv);
}
