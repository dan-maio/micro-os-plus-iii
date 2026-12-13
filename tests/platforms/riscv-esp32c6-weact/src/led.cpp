/*
 * led.cpp -- WeAct ESP32-C6-A: the WS2812 RGB LED on GPIO8, bit-banged
 * through the CPU's dedicated GPIO.
 *
 * A WS2812 takes 24 bits (G, R, B; MSB first), each a high pulse of about
 * 0.4 us (a 0; the chip reads up to ~0.55 us as 0) or 0.8 us (a 1), in a
 * period of about 1.25 us, then more than 50 us low to latch.
 *
 * The first version timed the pulses by polling MTIME over the bus: at
 * 40 MHz the reads and the GPIO register writes stretched the 0 pulse past
 * the chip's limit, every bit read as 1, and the LED stayed full white
 * whatever was sent (seen on the board). This one drives the pin from the
 * CPU itself: GPIO8 is routed in the GPIO matrix to the dedicated GPIO output
 * 0 (signal CPU_GPIO_OUT0, 28), which the core sets and clears with one CSR
 * instruction (CSR 0x805, cpu_gpio_out; ESP-IDF dedic_gpio_cpu_ll.h), and
 * the pulse widths are timed by the CPU's cycle counter (CSR 0x7E2, mpccr,
 * which the board enables at start-up) at board::CPU_HZ: high 0.35 us for a
 * 0 and 0.8 us for a 1, period 1.3 us, from one counter read at the rising
 * edge (the first version counted nops, which fixed it to one CPU clock).
 * Interrupts are masked for the frame (~31 us).
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <board.hpp>
#include <esp32c6.hpp>
#include <led.hpp>

namespace
{
  using namespace esp32c6;

  constexpr std::uint32_t pin_mask = 1u << board::LED_GPIO;
  constexpr std::uint32_t cpu_gpio_out0_signal = 28u;
  constexpr std::uint32_t gpio_oen_sel = 1u << 9;

  // "On" for on()/toggle(): a dim white.
  constexpr std::uint8_t on_level = 24u;

  bool g_on = false;

  void
  busy_wait_us (std::uint32_t us)
  {
    const std::uint64_t t0 = systimer_now ();
    const std::uint64_t n = static_cast<std::uint64_t> (us) * (SYSTIMER_HZ / 1000000u);
    while (systimer_now () - t0 < n)
      {
      }
  }

  void
  send (std::uint8_t r, std::uint8_t g, std::uint8_t b)
  {
    // G, R, B, most significant bit first, at bit 31.
    std::uint32_t bits = (static_cast<std::uint32_t> (g) << 24)
                         | (static_cast<std::uint32_t> (r) << 16)
                         | (static_cast<std::uint32_t> (b) << 8);
    std::uint32_t count = 24;
    const std::uint32_t one = 1u; // dedicated output 0

    // In CPU cycles (WS2812: T0H 0.4 +-0.15 us, T1H 0.8 +-0.15, period
    // 1.25 +-0.6).
    constexpr std::uint32_t cyc_per_10ns = board::CPU_HZ / 100000000u;
    constexpr std::uint32_t t0h = 35u * cyc_per_10ns;  // 0.35 us
    constexpr std::uint32_t t1h = 80u * cyc_per_10ns;  // 0.80 us
    constexpr std::uint32_t tbit = 130u * cyc_per_10ns; // 1.30 us
    static_assert (cyc_per_10ns >= 1u, "CPU clock too slow for this timing");

    std::uint32_t mstatus;
    __asm__ volatile("csrrci %0, mstatus, 8" : "=r"(mstatus)::"memory");

    std::uint32_t t0, now, high;
    __asm__ volatile(
        "1:\n"
        "  csrr  %[t0], 0x7e2\n"
        "  csrrs zero, 0x805, %[one]\n" // high
        "  mv    %[high], %[t1h]\n"
        "  bltz  %[bits], 2f\n"
        "  mv    %[high], %[t0h]\n"
        "2:\n"
        "  csrr  %[now], 0x7e2\n"
        "  sub   %[now], %[now], %[t0]\n"
        "  bltu  %[now], %[high], 2b\n"
        "  csrrc zero, 0x805, %[one]\n" // low
        "3:\n"
        "  csrr  %[now], 0x7e2\n"
        "  sub   %[now], %[now], %[t0]\n"
        "  bltu  %[now], %[tbit], 3b\n"
        "  slli  %[bits], %[bits], 1\n"
        "  addi  %[count], %[count], -1\n"
        "  bnez  %[count], 1b\n"
        : [bits] "+r"(bits), [count] "+r"(count), [t0] "=&r"(t0),
          [now] "=&r"(now), [high] "=&r"(high)
        : [one] "r"(one), [t0h] "r"(t0h), [t1h] "r"(t1h), [tbit] "r"(tbit)
        : "memory");

    __asm__ volatile("csrw mstatus, %0" ::"r"(mstatus) : "memory");

    busy_wait_us (80); // latch
  }
} // namespace

namespace led
{
  void
  init (void)
  {
    // Dedicated output 0 low and enabled at the CPU.
    __asm__ volatile("csrrc zero, 0x805, %0" ::"r"(1u));
    __asm__ volatile("csrrs zero, 0x803, %0" ::"r"(1u));
    // GPIO8: a GPIO (IO MUX function 1), driven by CPU_GPIO_OUT0 through the
    // GPIO matrix, its output enabled by GPIO_ENABLE.
    reg (GPIO_FUNC0_OUT_SEL_CFG + 4u * board::LED_GPIO)
        = cpu_gpio_out0_signal | gpio_oen_sel;
    const std::uintptr_t mux = io_mux_gpio (board::LED_GPIO);
    reg (mux) = (read (mux) & ~(7u << IO_MUX_MCU_SEL_S))
                | (IO_MUX_MCU_SEL_GPIO << IO_MUX_MCU_SEL_S);
    reg (GPIO_ENABLE_W1TS) = pin_mask;
    busy_wait_us (100);
    off ();
  }

  void
  set_rgb (std::uint8_t r, std::uint8_t g, std::uint8_t b)
  {
    send (r, g, b);
    g_on = (r | g | b) != 0u;
  }

  void
  on (void)
  {
    set_rgb (on_level, on_level, on_level);
  }

  void
  off (void)
  {
    set_rgb (0u, 0u, 0u);
  }

  void
  toggle (void)
  {
    if (g_on)
      {
        off ();
      }
    else
      {
        on ();
      }
  }

  bool
  is_on (void)
  {
    return g_on;
  }
} // namespace led
