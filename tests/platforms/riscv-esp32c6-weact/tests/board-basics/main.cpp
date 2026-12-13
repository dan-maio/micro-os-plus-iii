/*
 * board-basics (WeAct ESP32-C6-A) -- bring-up without the kernel.
 *
 * Links the port's kernel-free runtime (micro-os-plus::riscv-bare:
 * startup.S, trap.S, src/bare/runtime.cpp) and the board, nothing else.
 *
 *   - start-up: OpenOCD `reset halt`, load into SRAM, start at _start
 *     (0x40800000) -> board early init (watchdogs off, MTIME on, system
 *     timer on) -> C++ static constructors -> board init (UART0 115200) ->
 *     main()
 *   - mtvec: vectored, the port's 256-byte aligned table (the ESP32-C6's
 *     mtvec has no direct mode); MODE must read back 1
 *   - watchdogs: the timer groups' and the RTC watchdog's enable bits must
 *     read 0
 *   - CPU clock: the PLL, CPU_HS_DIV_NUM 0 (480 MHz / 3 = 160 MHz)
 *   - MTIME: must count, at TIMEBASE_HZ (riscv-board.hpp, 160 MHz). It is
 *     measured against the system timer, whose 16 MHz the TRM documents,
 *     over 0.5 s; within 1 % passes. Both counters are read back to back, so
 *     a semihosting halt does not skew the ratio (both keep counting).
 *   - the WS2812 LED on GPIO8: red, green, blue, yellow, cyan, magenta,
 *     white, 0.7 s each, then off (look at it; not judged).
 *
 * Verdict: RESULT line on the UART and semihosting; semihosting exit.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <cstdint>

#include <board.hpp>
#include <esp32c6.hpp>
#include <hw_result.hpp>
#include <led.hpp>
#include <riscv-board.hpp>
#include <semihosting.hpp>
#include <uart.hpp>

namespace
{
  struct ctor_probe
  {
    volatile bool ran = false;
    ctor_probe ()
    {
      ran = true;
    }
  };

  ctor_probe g_ctor_probe;

  void
  both (const char* s)
  {
    uart::write (s); // the whole console, semihosting included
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
    both (b);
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
    both (o);
  }

  void
  busy_wait_ms (std::uint32_t ms)
  {
    const std::uint64_t t0 = esp32c6::systimer_now ();
    const std::uint64_t n
        = static_cast<std::uint64_t> (ms) * (esp32c6::SYSTIMER_HZ / 1000u);
    while ((esp32c6::systimer_now () - t0) < n)
      {
      }
  }
} // namespace

extern "C" int
main (void)
{
  using namespace esp32c6;

  both ("\n=============================================\n");
  both ("  WeAct ESP32-C6-A - micro-os-plus-iii RISC-V port\n");
  both ("  board-basics : bring-up without the kernel\n");
  both ("=============================================\n");

  bool ok = true;

  both ("static ctor    : ");
  both (g_ctor_probe.ran ? "RAN\n" : "NOT RUN\n");
  ok = ok && g_ctor_probe.ran;

  // --- mtvec -----------------------------------------------------------------
  std::uint32_t mtvec;
  __asm__ volatile("csrr %0, mtvec" : "=r"(mtvec));
  both ("mtvec          : ");
  hex32 (mtvec);
  const bool vec_ok = ((mtvec & 3u) == 1u) && ((mtvec & 0xFFu) == 1u);
  both (vec_ok ? " (vectored, 256-byte aligned)\n" : " (NOT VECTORED/ALIGNED)\n");
  ok = ok && vec_ok;

  // --- misa ------------------------------------------------------------------
  std::uint32_t misa;
  __asm__ volatile("csrr %0, misa" : "=r"(misa));
  both ("misa           : ");
  hex32 (misa);
  both (" (reported)\n");

  // --- watchdogs -------------------------------------------------------------
  const bool tg0_off = (read (TIMG0_BASE + TIMG_WDTCONFIG0) & TIMG_WDT_EN) == 0u;
  const bool tg1_off = (read (TIMG1_BASE + TIMG_WDTCONFIG0) & TIMG_WDT_EN) == 0u;
  const bool rtc_off = (read (LP_WDT_CONFIG0) & LP_WDT_WDT_EN) == 0u;
  both ("watchdogs      : ");
  both ((tg0_off && tg1_off && rtc_off) ? "TG0, TG1, RTC off\n" : "STILL ENABLED\n");
  ok = ok && tg0_off && tg1_off && rtc_off;

  // --- CPU clock ---------------------------------------------------------------
  both ("clock at entry : SYSCLK_CONF ");
  hex32 (board::clock_at_entry.sysclk_conf);
  both (" CPU_FREQ_CONF ");
  hex32 (board::clock_at_entry.cpu_freq_conf);
  both (" (left by the firmware in flash)\n");
  const std::uint32_t sel = (read (PCR_SYSCLK_CONF) >> PCR_SOC_CLK_SEL_S) & 3u;
  both ("clock now      : SYSCLK_CONF ");
  hex32 (read (PCR_SYSCLK_CONF));
  both (" CPU_FREQ_CONF ");
  hex32 (read (PCR_CPU_FREQ_CONF));
  // 160 MHz: the PLL (sel 1), high-speed divider 0, no 120 MHz force.
  const bool at_160 = (sel == 1u)
                      && ((read (PCR_CPU_FREQ_CONF) >> 8) & 0xFFu) == 0u
                      && (read (PCR_CPU_FREQ_CONF) & (1u << 16)) == 0u;
  both (at_160 ? " (PLL, 160 MHz)\n" : " (NOT THE PLL AT 160 MHz)\n");
  ok = ok && at_160;

  // --- MTIME against the system timer ----------------------------------------
  const std::uint64_t m0 = mtime_now ();
  const std::uint64_t s0 = systimer_now ();
  busy_wait_ms (500);
  const std::uint64_t m1 = mtime_now ();
  const std::uint64_t s1 = systimer_now ();
  const std::uint64_t dm = m1 - m0;
  const std::uint64_t ds = s1 - s0;
  both ("MTIMECTL       : ");
  hex32 (read (CLINT_MTIMECTL));
  both ("\n");
  bool mtime_ok = (dm != 0u) && (ds != 0u);
  std::uint32_t hz = 0;
  if (mtime_ok)
    {
      hz = static_cast<std::uint32_t> ((dm * SYSTIMER_HZ) / ds);
      const std::uint32_t want = riscv_board::TIMEBASE_HZ;
      mtime_ok = (hz > want - want / 100u) && (hz < want + want / 100u);
    }
  both ("MTIME          : ");
  dec (hz / 1000u);
  both (" kHz against the 16 MHz system timer (want ");
  dec (riscv_board::TIMEBASE_HZ / 1000u);
  both (" kHz)\n");
  ok = ok && mtime_ok;

  // --- LED -------------------------------------------------------------------
  // Look at it: each colour for 0.7 s, then off. Not judged.
  both ("WS2812 (GPIO8) : red, green, blue, yellow, cyan, magenta, white, off\n");
  led::init ();
  struct colour
  {
    const char* name;
    std::uint8_t r, g, b;
  };
  static constexpr colour colours[] = {
    { "red", 40, 0, 0 },      { "green", 0, 40, 0 }, { "blue", 0, 0, 40 },
    { "yellow", 40, 40, 0 },  { "cyan", 0, 40, 40 }, { "magenta", 40, 0, 40 },
    { "white", 30, 30, 30 },
  };
  for (const auto& c : colours)
    {
      both ("  ");
      both (c.name);
      both ("\n");
      led::set_rgb (c.r, c.g, c.b);
      busy_wait_ms (700);
    }
  led::off ();
  both ("  off\n");

  both (ok ? "\nRESULT: PASS (board-basics)\n" : "\nRESULT: FAIL (board-basics)\n");
  uart::flush ();
  if (ok)
    {
      hw_result::ok ();
    }
  hw_result::fail ();
  for (;;)
    {
    }
  return 0;
}
