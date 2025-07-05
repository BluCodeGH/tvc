#include "stm32h5xx.h"
#include <stdint.h>
#include <memory.h>

extern uint32_t _etext, _sdata, _edata, _sbss, _ebss, _sidata;
void main(void);

void startup(void) {
    SystemInit();
    // Copy .data from FLASH to SRAM
    size_t data_size = (size_t)&_edata - (size_t)&_sdata;
    uint8_t *flash_data = (uint8_t*) &_sidata; // Data load address (in flash)
    uint8_t *sram_data = (uint8_t*) &_sdata; // Data virtual address (in sram)

    for (uint32_t i = 0; i < data_size; i++)
    {
        sram_data[i] = flash_data[i];
    }

    // Zero-fill .bss section in SRAM
    uint32_t bss_size = (size_t)&_ebss - (size_t)&_sbss;
    uint8_t *bss = (uint8_t*) &_sbss;

    for (uint32_t i = 0; i < bss_size; i++)
    {
        bss[i] = 0;
    }

    main();

    while (1);
}

void default_handler(void) {
    while (1);
}
