/*
 * board.hpp -- WeAct Studio ESP32-C6-A: the board's facts.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */
#pragma once

#include <cstdint>

#include <esp32c6-clock.hpp>
#include <riscv-board.hpp>

namespace board
{
  inline constexpr std::uint32_t UART_BAUD = 115200u;
  // The port's time base (CLINT MTIME), as the shared RISC-V tests name it.
  inline constexpr std::uint32_t TIMEBASE_HZ = riscv_board::TIMEBASE_HZ;
  // The crystal (UART0's clock) and the CPU clock (the 480 MHz PLL divided
  // by 3, clock_to_pll_160()): the device package's.
  inline constexpr std::uint32_t XTAL_HZ = esp32c6::XTAL_HZ;
  inline constexpr std::uint32_t CPU_HZ = esp32c6::CPU_HZ;
  inline constexpr std::uint32_t CPU_HZ_NOMINAL = CPU_HZ;
  // The WS2812 RGB LED's data pin.
  inline constexpr unsigned LED_GPIO = 8u;

  // The chip's watchdogs and clocks (esp32c6-clock.hpp), under the board's
  // names: watchdogs_disable(), clock_to_xtal(), clock_to_pll_160(),
  // clock_at_entry (what the clock registers held at entry).
  using esp32c6::clock_at_entry;
  using esp32c6::clock_state;
  using esp32c6::clock_to_pll_160;
  using esp32c6::clock_to_xtal;
  using esp32c6::rom_delay_us;
  using esp32c6::rom_set_cpu_mhz;
  using esp32c6::watchdogs_disable;

  // The banner every test prints before main() (src/banner.cpp).
  void
  print_banner (void);
} // namespace board
