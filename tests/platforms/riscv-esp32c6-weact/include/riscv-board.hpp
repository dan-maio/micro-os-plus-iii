/*
 * riscv-board.hpp -- WeAct Studio ESP32-C6-A (Espressif ESP32-C6).
 *
 * The HP core has a CLINT (ESP32-C6 TRM, 1.7 "Core Local Interrupts";
 * ESP-IDF soc/esp32c6/register/soc/clint_reg.h): at 0x20001800 MSIP, at
 * +0x4 MTIMECTL (MTCE counter enable, MTIE interrupt enable, MTIP, MTOF), at
 * +0x8 the 64-bit MTIME and at +0x10 the 64-bit MTIMECMP, both read and
 * written as 32-bit halves. One hart, so no strides.
 *
 * The time CSR is not used: the port reads MTIME over MMIO (TIME_CSR false).
 *
 * TIMEBASE_HZ: the TRM does not say which clock MTIME counts; measured, it
 * counts the CPU clock. The board runs the CPU at 160 MHz (the 480 MHz PLL
 * divided by 3, board::clock_to_pll_160()), so MTIME counts 160 MHz.
 * board-basics measures it against the system timer (documented: 16 MHz)
 * and fails if it is not.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */
#pragma once

#include <cstddef>
#include <cstdint>

namespace riscv_board
{
  inline constexpr std::uintptr_t CLINT_MSIP = 0x20001800u;
  inline constexpr std::uintptr_t CLINT_MSIP_STRIDE = 0u;
  inline constexpr std::uintptr_t CLINT_MTIME = 0x20001808u;
  inline constexpr std::uintptr_t CLINT_MTIMECMP = 0x20001810u;
  inline constexpr std::uintptr_t CLINT_MTIMECMP_STRIDE = 0u;
  inline constexpr bool MTIMECMP_SPLIT32 = true;
  inline constexpr bool MTIME_READABLE = true;
  inline constexpr bool TIME_CSR = false;

  // MTIME counts the CPU clock: 160 MHz.
  inline constexpr std::uint32_t TIMEBASE_HZ = 160000000u;
} // namespace riscv_board

extern "C"
{
  void riscv_board_initialize_early (void);
  void riscv_board_initialize (void);
  void riscv_board_console_write (const char* s, std::size_t n);
}
