#![no_main]
#![no_std]

use cortex_m_rt::entry;
use stm32h5::stm32h523;
use core::panic::PanicInfo;

#[inline(never)]
#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    loop {}
}

#[entry]
fn main() -> ! {
    let peripherals = stm32h523::Peripherals::take().unwrap();

    //set_field(&RCC->CCIPR5, RCC_CCIPR5_CKERPSEL, 0x0); // use HSI as per_ck

    //set_field(&RCC->CFGR2, RCC_CFGR2_PPRE1, 0x5); // set rcc_pclk1 (16 MHz) = rcc_hclk (64 MHz) / 4

    //RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    peripherals.RCC.ahb2enr().write(|w| w.gpioaen().enabled());

    peripherals.GPIOA.moder().write(|w| w.mode10().output());
    peripherals.GPIOA.odr().write(|w| w.od10().low());
    let mut i;
    loop {
        i = 0;
        loop {
            i += 1;
            if i > 800000 { break; }
        }
        peripherals.GPIOA.odr().write(|w| w.od10().high());
        i = 0;
        loop {
            i += 1;
            if i > 800000 { break; }
        }
        peripherals.GPIOA.odr().write(|w| w.od10().low());
    }
}
