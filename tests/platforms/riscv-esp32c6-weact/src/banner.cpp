/*
 * banner.cpp -- WeAct ESP32-C6-A: the banner every test prints first.
 *
 * Printed by riscv_board_initialize(), after the console is up and before
 * main(), through the console (the UART and, on a hardware image under
 * OpenOCD, semihosting). It names the test and the board, and shows what the
 * test runs on: the core, the clock as found and as set, the memory, the
 * console, and where the image comes from.
 *
 * Per image, from cmake/artefacts.cmake: UOS_TEST_NAME, UOS_BUILD_TYPE and
 * the `git describe` of the kernel, the port and this repository
 * (UOS_GIT_KERNEL, UOS_GIT_PORT, UOS_GIT_BOARD).
 *
 * Plain formatting (no printf): board-basics links no C library start-up.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <cstddef>
#include <cstdint>

#include <board.hpp>
#include <esp32c6.hpp>
#include <flash.hpp>
#include <riscv-board.hpp>

// The kernel's configuration, for the tick rate (absent from board-basics,
// which has no kernel).
#if __has_include(<cmsis-plus/os-app-config.h>)
#include <cmsis-plus/os-app-config.h>
#endif

#if !defined(UOS_TEST_NAME)
#define UOS_TEST_NAME "?"
#endif
#if !defined(UOS_BUILD_TYPE)
#define UOS_BUILD_TYPE "?"
#endif
#if !defined(UOS_GIT_KERNEL)
#define UOS_GIT_KERNEL "?"
#endif
#if !defined(UOS_GIT_PORT)
#define UOS_GIT_PORT "?"
#endif
#if !defined(UOS_GIT_BOARD)
#define UOS_GIT_BOARD "?"
#endif

extern "C"
{
  extern char _start[];
  extern char _Heap_Begin[];
  extern char _Heap_Limit[];
  extern char __stack_top[];
}

namespace
{
  void
  out (const char* s)
  {
    std::size_t n = 0;
    while (s[n] != '\0')
      {
        ++n;
      }
    riscv_board_console_write (s, n);
  }

  void
  hex32 (std::uint32_t v)
  {
    char b[11] = { '0', 'x' };
    for (int i = 7; i >= 0; --i)
      {
        const unsigned d = (v >> (i * 4)) & 0xFu;
        b[2 + 7 - i] = static_cast<char> (d < 10 ? '0' + d : 'a' + d - 10);
      }
    b[10] = '\0';
    out (b);
  }

  void
  dec (std::uint32_t v)
  {
    char b[11];
    int n = 0;
    do
      {
        b[n++] = static_cast<char> ('0' + v % 10u);
        v /= 10u;
      }
    while (v != 0u);
    char o[11];
    for (int i = 0; i < n; ++i)
      {
        o[i] = b[n - 1 - i];
      }
    o[n] = '\0';
    out (o);
  }

  // The CPU clock a SYSCLK_CONF / CPU_FREQ_CONF pair gives (ESP32-C6 TRM,
  // table 8-3; ESP-IDF clk_tree_ll.h): the crystal 40 MHz with its low-speed
  // divider, or the 480 MHz PLL through the fixed /3 (HP_ROOT 160 MHz) and
  // the high-speed divider (120 MHz: divider 1 with CPU_HS_120M_FORCE).
  std::uint32_t
  cpu_mhz (std::uint32_t sysclk_conf, std::uint32_t cpu_freq_conf)
  {
    const std::uint32_t sel
        = (sysclk_conf >> esp32c6::PCR_SOC_CLK_SEL_S) & 3u;
    if (sel == 0u)
      {
        return 40u / ((cpu_freq_conf & 0xFFu) + 1u);
      }
    if (sel == 1u)
      {
        const std::uint32_t hs = (cpu_freq_conf >> 8) & 0xFFu;
        if (hs == 0u && (cpu_freq_conf & (1u << 16)) != 0u)
          {
            return 120u;
          }
        return 160u / (hs + 1u);
      }
    return 20u; // RC_FAST, about 17.5 MHz
  }

  const char*
  clock_name (std::uint32_t sysclk_conf)
  {
    switch ((sysclk_conf >> esp32c6::PCR_SOC_CLK_SEL_S) & 3u)
      {
      case 0u:
        return "crystal";
      case 1u:
        return "PLL";
      default:
        return "RC_FAST";
      }
  }
} // namespace

namespace board
{
  void
  print_banner (void)
  {
    using namespace esp32c6;

    std::uint32_t misa;
    __asm__ volatile("csrr %0, misa" : "=r"(misa));

    const auto start = reinterpret_cast<std::uintptr_t> (_start);
    const auto heap = reinterpret_cast<std::uintptr_t> (_Heap_Begin);
    const auto heap_end = reinterpret_cast<std::uintptr_t> (_Heap_Limit);
    const auto top = reinterpret_cast<std::uintptr_t> (__stack_top);

    out ("\n");
    out ("+----------------------------------------------------------------+\n");
    out ("|  micro-os-plus-iii (uOS++ III) on the WeAct ESP32-C6-A          |\n");
    out ("+----------------------------------------------------------------+\n");
    out ("  test     : " UOS_TEST_NAME " (" UOS_BUILD_TYPE ")\n");
    out ("  board    : WeAct Studio ESP32-C6-A (ESP32-C6-WROOM-1 module)\n");
    out ("  chip     : Espressif ESP32-C6, HP core, RV32IMAC, machine mode\n");
    out ("  misa     : ");
    hex32 (misa);
    out ("\n");

    out ("  clock    : found ");
    dec (cpu_mhz (clock_at_entry.sysclk_conf, clock_at_entry.cpu_freq_conf));
    out (" MHz (");
    out (clock_name (clock_at_entry.sysclk_conf));
    out (", left by what ran before), now ");
    dec (cpu_mhz (read (PCR_SYSCLK_CONF), read (PCR_CPU_FREQ_CONF)));
    out (" MHz (");
    out (clock_name (read (PCR_SYSCLK_CONF)));
    out (")\n");
    out ("  timebase : CLINT MTIME ");
    dec (riscv_board::TIMEBASE_HZ / 1000000u);
    out (" MHz (counts the CPU clock), system timer 16 MHz\n");
#if defined(OS_INTEGER_SYSTICK_FREQUENCY_HZ)
    out ("  tick     : ");
    dec (OS_INTEGER_SYSTICK_FREQUENCY_HZ);
    out (" Hz (the kernel's system tick)\n");
#else
    out ("  tick     : none (no kernel in this test)\n");
#endif

    out ("  memory   : SRAM ");
    hex32 (start);
    out ("..");
    hex32 (top);
    out (" (");
    dec ((top - start) / 1024u);
    out (" KiB), image ");
    dec ((heap - start) / 1024u);
    out (" KiB, heap ");
    dec ((heap_end - heap) / 1024u);
    out (" KiB\n");
    const std::uint32_t id = flash::jedec_id ();
    const std::uint32_t fsize = flash::size_bytes (id);
    out ("  flash    : ");
    if (fsize != 0u)
      {
        dec (fsize / (1024u * 1024u));
        out (" MiB, JEDEC ID ");
        hex32 (id);
        const char* mk = flash::maker (id);
        if (mk != nullptr)
          {
            out (" (");
            out (mk);
            out (")");
          }
        out (fsize == 4u * 1024u * 1024u   ? ", module ESP32-C6-WROOM-1-N4"
             : fsize == 8u * 1024u * 1024u ? ", module ESP32-C6-WROOM-1-N8"
                                           : "");
        out ("\n");
      }
    else
      {
        out ("unknown (JEDEC ID ");
        hex32 (id);
        out (")\n");
      }
    out ("  console  : UART0 GPIO16/17 115200 8N1, USB Serial/JTAG (ttyACM), semihosting\n");
    out ("  LED      : WS2812 RGB on GPIO8 (dedicated GPIO)\n");
    out ("  loaded   : OpenOCD over the built-in USB Serial/JTAG, run from SRAM\n");
    out ("  compiler : GCC " __VERSION__ "\n");
    out ("  built    : " __DATE__ " " __TIME__ "\n");
    out ("  sources  : kernel " UOS_GIT_KERNEL ", port " UOS_GIT_PORT
         ", board " UOS_GIT_BOARD "\n");
    out ("+----------------------------------------------------------------+\n");
    out ("\n");
  }
} // namespace board
