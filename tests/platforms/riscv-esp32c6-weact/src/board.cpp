/*
 * board.cpp -- WeAct Studio ESP32-C6-A: start-up and console.
 *
 * The images are loaded into SRAM by OpenOCD after `reset halt`, so the chip
 * is close to its reset state, except for the clocks: that reset is a CPU
 * reset only, so the clocks are what the firmware in flash set (measured:
 * the PLL, 160 MHz). The board puts the CPU on the 40 MHz crystal, then on
 * the PLL at 160 MHz through ESP-IDF's steps, sets up UART0 (from the
 * crystal, whatever the CPU clock) and stops the watchdogs, which would
 * reset the chip mid-test. Espressif's OpenOCD stops the watchdogs when it
 * halts the core; they are stopped here again, so that an image started any
 * other way does not depend on it. The clock and watchdog code is the
 * device package's (micro-os-plus-iii-devices-esp32, esp32c6-clock.hpp).
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <board.hpp>
#include <esp32c6-clock.hpp>
#include <esp32c6.hpp>
#include <riscv-board.hpp>
#include <uart.hpp>
#include <usb-serial.hpp>

#if defined(HW_BUILD) && defined(SEMIHOST)
#include <riscv-hart.hpp>
#include <semihosting.hpp>
#endif

// The test's chip set-up hook; none by default.
extern "C" void __attribute__ ((weak)) board_chip_init (void)
{
}

extern "C" void
riscv_board_initialize_early (void)
{
  using namespace esp32c6;

  board::watchdogs_disable ();

  // A known clock, whatever the firmware in flash left (OpenOCD resets the
  // CPU only). Recorded first: .bss is cleared before this runs, and the
  // record is written after it, so it survives.
  board::clock_at_entry.sysclk_conf = read (PCR_SYSCLK_CONF);
  board::clock_at_entry.cpu_freq_conf = read (PCR_CPU_FREQ_CONF);
  board::clock_to_xtal ();

  // The ROM's busy-wait delays (ets_delay_us(), used by the ROM and the
  // Wi-Fi/PHY libraries) count Espressif's performance counter, CSR 0x7E2
  // (read as 0x802), against the ROM's cycles-per-µs. OpenOCD's CPU reset
  // leaves the counter stopped (measured: mpcer 0, mpccr stuck at 0, so
  // every ets_delay_us() spins for ever); the firmware in flash had
  // enabled it (mpcer 1, mpcmr 1). Count cycles (PCER bit 0), enable
  // (PCMR bit 0), and tell the ROM the clock the CPU now runs at.
  __asm__ volatile("csrw 0x7e0, %0" ::"r"(1u)); // mpcer: count cycles
  __asm__ volatile("csrw 0x7e1, %0" ::"r"(1u)); // mpcmr: count enable
  board::rom_set_cpu_mhz (40u); // the crystal, set just above

  // Every test runs at 160 MHz (CPU_HZ), from a known start: the crystal.
  board::clock_to_pll_160 ();

  // A test's chip set-up (the Wi-Fi tests: ESP-IDF's bootloader and
  // start-up clock and power code, which also puts the CPU at 160 MHz and
  // sets the ROM's cycles-per-µs itself). It re-arms the RTC watchdog
  // (CONFIG_BOOTLOADER_WDT_ENABLE in esp_clk_init()), as ESP-IDF's
  // bootloader does; ESP-IDF's application turns it off later, and so does
  // this board, right after.
  board_chip_init ();
  board::watchdogs_disable ();

  // The port's time base: the CLINT counter, and its interrupt enabled at
  // the CLINT (the port enables mie.MTIE once the comparator is set).
  reg (CLINT_MTIMECTL) = MTIMECTL_MTCE | MTIMECTL_MTIE;

  // The system timer, unit 0: the 16 MHz reference board-basics measures
  // MTIME against.
  reg (SYSTIMER_CONF)
      = read (SYSTIMER_CONF) | SYSTIMER_CLK_EN | SYSTIMER_UNIT0_WORK_EN;
}

extern "C" void
riscv_board_initialize (void)
{
  uart::init (board::UART_BAUD);
  board::print_banner ();
}

// The console (trace, stdout): UART0 (the "UART" connector, through the
// board's USB-UART bridge), the USB Serial/JTAG's serial port (the "USB"
// connector, the host's ttyACM), and on a hardware image under the debugger
// also semihosting, so the run's output reaches OpenOCD. Not from a trap: a semihosting call halts the core
// (the trap report writes semihosting itself).
extern "C" void
riscv_board_console_write (const char* s, std::size_t n)
{
  uart::write_uart_only (s, n);
  usb_serial::write (s, n);
#if defined(HW_BUILD) && defined(SEMIHOST)
  if (semihosting::attached () && !riscv::in_trap ())
    {
      semihosting::write_buf (s, n);
    }
#endif
}
