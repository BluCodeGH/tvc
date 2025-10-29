#include "regs.h"
#include "util/assert.h"
#include "stm32h5xx.h"
#include "util/util.h"

void set_chepnr(uint32_t endpoint, uint32_t mask, uint32_t val) {
    assert(endpoint < 8);
    volatile uint32_t *chp = &USB_DRD_FS->CHEP0R + endpoint;

    assert(mask != 0);
    uint32_t wt = 0x00007070; // writing a 1 toggles this bit
    uint32_t w0 = 0x00008080; // writing a 0 clears this bit
    uint32_t rw = 0x0000070F; // normal read/write

    uint32_t offset = __builtin_ctz(mask);
    val <<= offset;
    assert((val & ~mask) == 0);

    uint32_t res = w0 | (*chp & rw); // value to write to not change reg
    res |= (*chp ^ val) & mask & wt; // set required toggles
    res &= ~(mask & ~val & w0); // clear required w0 bits
    res &= ~(mask & rw); // clear required rw bits
    res |= val & rw; // set required rw bits
    *chp = res;
}

uint32_t get_chepnr(uint32_t endpoint, uint32_t mask) {
    assert(endpoint < 8);
    volatile uint32_t *chp = &USB_DRD_FS->CHEP0R + endpoint;
    return get_field(*chp, mask);
}

void read_pma(uint32_t endpoint, packet_t *dest) {
    uint32_t pma_addr = get_field(USB_DRD_PMA_BUFF[endpoint].RXBD, USB_PMA_RXBD_ADDR);
    dest->len = get_field(USB_DRD_PMA_BUFF[endpoint].RXBD, USB_PMA_RXBD_COUNT);
    assert(dest->len <= PACKET_SIZE);
    volatile uint32_t *source = (volatile uint32_t *)(USB_DRD_PMAADDR + pma_addr);
    uint32_t i;
    for (i = 0; i + 3 < dest->len; i += 4) {
        *(uint32_t *)(dest->data + i) = *source;
        source++;
    }
    for (; i < dest->len; i += 1) {
        dest->data[i] = (*source >> ((i % 4) * 8)) & 0xFF;
        dest++;
    }
}

void write_pma(uint32_t endpoint, const packet_t *source) {
    uint32_t pma_addr = get_field(USB_DRD_PMA_BUFF[endpoint].TXBD, USB_PMA_TXBD_ADDR);
    volatile uint32_t *dest = (volatile uint32_t *)(USB_DRD_PMAADDR + pma_addr);
    uint32_t i;
    for (i = 0; i + 3 < source->len; i += 4) {
        *dest = *(uint32_t *)(source->data + i);
        dest++;
    }
    if (i < source->len) {
        uint32_t mask = (1 << ((source->len - i) * 8)) - 1;
        uint32_t last = *(uint32_t *)(source->data + i) & mask;
        *dest = last;
    }
}

void start_transmit(uint32_t endpoint, const packet_t *data) {
    write_pma(endpoint, data);
    set_field(&USB_DRD_PMA_BUFF[endpoint].TXBD, USB_PMA_TXBD_COUNT, data->len);
    set_chepnr(endpoint, USB_CHEP_TX_STTX, 0x3); // STATTX = VALID
}
