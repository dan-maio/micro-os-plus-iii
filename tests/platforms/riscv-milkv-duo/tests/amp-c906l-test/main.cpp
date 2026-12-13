/*
 * amp-c906l-test -- the CV1800B's second C906 started, and the two cores
 * talking in both directions.
 *
 * The CV1800B has two T-Head C906 cores: the main one, which runs µOS++
 * (850 MHz after the minimal fip's BL2), and a second, "little" one, which
 * Sophgo's SDK gives its own FreeRTOS. They do not share a coherent cache,
 * so this is AMP, not SMP: the second core runs a small integer-only loop
 * from this image, and the two exchange messages through DDR, one 64-byte
 * cache line per direction.
 *
 *   1. The second core's clock (clk_c906_1, set by BL2's sys_pll_init;
 *      measured: DISPPLL 1188 MHz / 2 = 594 MHz) and reset state are
 *      reported.
 *   2. The main core writes its D-cache back to DDR (this image was loaded
 *      through it by OpenOCD), then releases the second core at
 *      c906l_entry, with the FSBL's own sequence (plat/cv180x/platform.c,
 *      reset_c906l): reset held (0x03003024 bit 6 = 0), boot-address enable
 *      (SEC_SYS + 0x04 bit 13), the 64-bit start address (SEC_SYS + 0x20,
 *      + 0x24), reset released.
 *   3. Hello, second -> main: magic, mhartid, misa, mhcr (its caches),
 *      mcycle.
 *   4. Ping-pong, main -> second -> main: 1000 random values, each answered
 *      with a function of the value and its number; every answer checked,
 *      the round trip timed.
 *   5. Stream, second -> main: 500 messages the second core originates,
 *      each acknowledged by the main core before the next (flow control),
 *      every payload checked.
 *   6. Stop: the second core reports its own counts; the main core holds it
 *      in reset again, so the next test starts with it stopped.
 *
 * Cache rules. The main core's D-cache is on: what it writes for the second
 * core is cleaned to DDR (th.dcache.civa), and every line it reads from the
 * second core is invalidated first. The main core writes only the
 * main-to-second line, the second core only the others. The second core
 * starts with its caches off (mhcr, reported in the hello), so its loads and
 * stores go to DDR -- but only once it completes them with th.sync.s (it
 * sets mxstatus.THEADISAEE for that, as BL2 does on the main core). The
 * plain RISC-V fence is not enough (measured: without th.sync.s, a polled
 * line was seen only after a later store of the same core, about 5.8 ms
 * per message; with it, a round trip takes about 4.1 us). A trap on the
 * second core is recorded in its own line and reported.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <cmsis-plus/rtos/os.h>
#include <cmsis-plus/diag/trace.h>

#include <cinttypes>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>

#include <board.hpp>
#include <clint.hpp>
#include <hw_result.hpp>
#include <riscv-board.hpp>
#include <uart.hpp>

using namespace os::rtos;

// ----------------------------------------------------------------------------
// Shared with the second core: one 64-byte line per writer and purpose.

struct alignas (64) line_t
{
  volatile std::uint64_t w[8];
};
static_assert (sizeof (line_t) == 64);

extern "C"
{
  // Written by the main core only.
  alignas (64) line_t amp_to_little;
  // Written by the second core only.
  alignas (64) line_t amp_to_big;
  alignas (64) line_t amp_info;
  alignas (64) line_t amp_fault;
  // The second core's stack (in .bss, inside the image, below the heap).
  alignas (64) std::uint8_t amp_little_stack[16 * 1024];

  [[noreturn]] void
  c906l_main (void);
  void
  c906l_entry (void);
}

namespace
{
  // Message fields.
  // amp_to_little: [0] command sequence, [1] command, [2] argument,
  //                [3] stream acknowledgement (last message number seen).
  // amp_to_big:    [0] reply sequence, [1] reply value,
  //                [4] stream message number, [5] stream payload,
  //                [6] stream: the second core's mcycle,
  //                [7] done magic, then [2] pings answered, [3] streamed.
  // amp_info:      [0] hello magic, [1] mhartid, [2] misa, [3] mhcr,
  //                [4] mcycle at entry; then, while waiting for commands,
  //                [5] loop count, [6] the command sequence last read.
  // amp_fault:     [0] fault magic, [1] mcause, [2] mepc, [3] mtval.
  constexpr std::uint64_t CMD_PING = 1;
  constexpr std::uint64_t CMD_STREAM = 2;
  constexpr std::uint64_t CMD_STOP = 3;

  constexpr std::uint64_t HELLO_MAGIC = 0xC906'1111'A110'0E11ull;
  constexpr std::uint64_t DONE_MAGIC = 0xC906'D0DE'0000'0001ull;
  constexpr std::uint64_t FAULT_MAGIC = 0xC906'FA17'0000'0001ull;

  constexpr unsigned PINGS = 1000;
  constexpr unsigned STREAM = 500;

  // The answer to a ping, computed by both cores.
  constexpr std::uint64_t
  ping_answer (std::uint64_t v, std::uint64_t seq)
  {
    return (v * 0x9E3779B97F4A7C15ull) ^ (seq << 32) ^ 0xA5A5A5A5ull;
  }

  // A stream message's payload, computed by both cores.
  constexpr std::uint64_t
  stream_payload (std::uint64_t k)
  {
    std::uint64_t x = k * 0xD1B54A32D192ED03ull + 0x8CB92BA72F3D8DD7ull;
    x ^= x >> 29;
    return x;
  }
} // namespace

// ----------------------------------------------------------------------------
// The second core. Integer-only code, caches off, no interrupts.

__asm__ (R"(
    .section .text.c906l_entry, "ax", @progbits
    .globl  c906l_entry
    .balign 64
c906l_entry:
    csrw    mie, zero
    csrci   mstatus, 8
    /* mxstatus.THEADISAEE (bit 22): the T-Head instructions (th.sync.s),
     * as the main core's BL2 sets it. */
    li      t0, 1 << 22
    csrs    0x7c0, t0
    .option push
    .option norelax
    la      gp, __global_pointer$
    .option pop
    la      t0, c906l_trap
    csrw    mtvec, t0
    la      sp, amp_little_stack
    li      t0, 16 * 1024
    add     sp, sp, t0
    call    c906l_main
1:  wfi
    j       1b

    .balign 4
c906l_trap:
    la      t0, amp_fault
    csrr    t1, mcause
    sd      t1, 8(t0)
    csrr    t1, mepc
    sd      t1, 16(t0)
    csrr    t1, mtval
    sd      t1, 24(t0)
    fence   w, w
    li      t1, 0xC906FA1700000001
    sd      t1, 0(t0)
    fence   w, w
2:  wfi
    j       2b
    .text
)");

namespace
{
  // Completes this core's earlier loads and stores, and makes its next
  // loads go to memory: the C906's plain fence does not (measured: without
  // it, a polled line was seen only after a later store of this core).
  inline void __attribute__ ((always_inline))
  little_sync (void)
  {
    __asm__ volatile(".option push\n"
                     ".option arch, +xtheadsync\n"
                     "th.sync.s\n"
                     ".option pop" ::
                         : "memory");
  }

  inline std::uint64_t __attribute__ ((always_inline))
  little_mcycle (void)
  {
    std::uint64_t v;
    __asm__ volatile("csrr %0, mcycle" : "=r"(v));
    return v;
  }
} // namespace

extern "C" [[noreturn]] void __attribute__ ((noinline))
c906l_main (void)
{
  std::uint64_t hart, isa, hcr, xst;
  __asm__ volatile("csrr %0, 0x7c0" : "=r"(xst)); // mxstatus (T-Head)
  __asm__ volatile("csrr %0, mhartid" : "=r"(hart));
  __asm__ volatile("csrr %0, misa" : "=r"(isa));
  __asm__ volatile("csrr %0, 0x7c1" : "=r"(hcr)); // mhcr (T-Head)

  amp_info.w[1] = hart;
  amp_info.w[2] = isa;
  amp_info.w[3] = hcr;
  amp_info.w[4] = little_mcycle ();
  amp_info.w[7] = xst;
  little_sync ();
  amp_info.w[0] = HELLO_MAGIC;
  little_sync ();

  std::uint64_t last_seq = 0;
  std::uint64_t pings = 0;
  std::uint64_t streamed = 0;
  std::uint64_t loops = 0;
  for (;;)
    {
      little_sync ();
      const std::uint64_t seq = amp_to_little.w[0];
      if (seq == last_seq)
        {
          if ((++loops & 0xFFFu) == 0)
            {
              amp_info.w[6] = seq;
              amp_info.w[5] = loops;
            }
          continue;
        }
      __asm__ volatile("fence r, r" ::: "memory");
      last_seq = seq;
      const std::uint64_t cmd = amp_to_little.w[1];
      const std::uint64_t arg = amp_to_little.w[2];

      if (cmd == CMD_PING)
        {
          amp_to_big.w[1] = ping_answer (arg, seq);
          little_sync ();
          amp_to_big.w[0] = seq;
          little_sync ();
          ++pings;
        }
      else if (cmd == CMD_STREAM)
        {
          for (std::uint64_t k = 1; k <= arg; ++k)
            {
              amp_to_big.w[5] = stream_payload (k);
              amp_to_big.w[6] = little_mcycle ();
              little_sync ();
              amp_to_big.w[4] = k;
              little_sync ();
              // Wait for the main core's acknowledgement.
              while (amp_to_little.w[3] != k)
                {
                  little_sync ();
                }
              __asm__ volatile("fence r, r" ::: "memory");
              ++streamed;
            }
          amp_to_big.w[0] = seq;
          little_sync ();
        }
      else if (cmd == CMD_STOP)
        {
          amp_to_big.w[2] = pings;
          amp_to_big.w[3] = streamed;
          little_sync ();
          amp_to_big.w[7] = DONE_MAGIC;
          amp_to_big.w[0] = seq;
          little_sync ();
          for (;;)
            {
              __asm__ volatile("wfi");
            }
        }
    }
}

// ----------------------------------------------------------------------------
// The main core.

namespace
{
  // CV1800B registers (FSBL plat/cv180x: platform.c, platform_def.h).
  constexpr std::uintptr_t RST_C906L = 0x03003024; // bit 6: 0 = in reset
  constexpr std::uint32_t RST_C906L_BIT = 1u << 6;
  constexpr std::uintptr_t SEC_SYS = 0x020B0000;
  constexpr std::uintptr_t CLK_SEL = 0x03002020;     // bit 24: clk_c906_1
  constexpr std::uintptr_t CLK_C906_1 = 0x03002138;  // [20:16] div, [9:8] src
  constexpr std::uintptr_t CLK_BYP0 = 0x03002030;    // bypass to the crystal

  inline volatile std::uint32_t&
  reg32 (std::uintptr_t a)
  {
    return *reinterpret_cast<volatile std::uint32_t*> (a);
  }

  // T-Head cache operations (XTheadCmo; mxstatus.THEADISAEE, set by BL2).
  inline void
  dcache_civa (const volatile void* p)
  {
    __asm__ volatile(".option push\n"
                     ".option arch, +xtheadcmo, +xtheadsync\n"
                     "th.dcache.civa %0\n"
                     "th.sync.s\n"
                     ".option pop" ::"r"(p)
                     : "memory");
  }

  inline void
  dcache_call (void)
  {
    __asm__ volatile(".option push\n"
                     ".option arch, +xtheadcmo, +xtheadsync\n"
                     "th.dcache.call\n"
                     "th.sync.s\n"
                     ".option pop" ::
                         : "memory");
  }

  // A line written by the second core, as it is in DDR now.
  inline void
  fetch (const line_t& l)
  {
    dcache_civa (&l);
  }

  // A line written by the main core, pushed to DDR.
  inline void
  publish (const line_t& l)
  {
    dcache_civa (&l);
  }

  void
  out (const char* s)
  {
    uart::write (s);
  }

  void
  outf (const char* fmt, ...) __attribute__ ((format (printf, 1, 2)));

  void
  outf (const char* fmt, ...)
  {
    char b[192];
    va_list ap;
    va_start (ap, fmt);
    std::vsnprintf (b, sizeof (b), fmt, ap);
    va_end (ap);
    out (b);
  }

  constexpr std::uint64_t HZ = riscv_board::TIMEBASE_HZ;

  bool
  fault_reported (void)
  {
    fetch (amp_fault);
    if (amp_fault.w[0] != FAULT_MAGIC)
      {
        return false;
      }
    outf ("  second core trapped: mcause 0x%" PRIx64 ", mepc 0x%" PRIx64
          ", mtval 0x%" PRIx64 "\n",
          amp_fault.w[1], amp_fault.w[2], amp_fault.w[3]);
    return true;
  }

  // Wait until `l.w[i] == want`; false on timeout or a fault.
  bool
  wait_for (const line_t& l, unsigned i, std::uint64_t want,
            std::uint64_t timeout_us)
  {
    const std::uint64_t t0 = clint::now ();
    const std::uint64_t limit = timeout_us * HZ / 1000000u;
    for (;;)
      {
        fetch (l);
        if (l.w[i] == want)
          {
            return true;
          }
        if (clint::now () - t0 > limit)
          {
            fault_reported ();
            return false;
          }
      }
  }

  void
  hold_in_reset (void)
  {
    reg32 (RST_C906L) &= ~RST_C906L_BIT;
  }

  void
  release_at (std::uintptr_t entry)
  {
    // plat/cv180x/platform.c, reset_c906l().
    reg32 (RST_C906L) &= ~RST_C906L_BIT;
    reg32 (SEC_SYS + 0x04) |= 1u << 13;
    reg32 (SEC_SYS + 0x20) = static_cast<std::uint32_t> (entry);
    reg32 (SEC_SYS + 0x24)
        = static_cast<std::uint32_t> (static_cast<std::uint64_t> (entry) >> 32);
    reg32 (RST_C906L) |= RST_C906L_BIT;
  }

  void
  misa_letters (std::uint64_t misa, char* s)
  {
    const unsigned mxl = static_cast<unsigned> (misa >> 62);
    s += std::sprintf (s, "RV%u", mxl == 2 ? 64u : mxl == 1 ? 32u : 128u);
    for (unsigned b = 0; b < 26; ++b)
      {
        if (misa & (1ull << b))
          {
            *s++ = static_cast<char> ('A' + b);
          }
      }
    *s = '\0';
  }

  std::uint64_t rng_state = 0x243F6A8885A308D3ull;

  std::uint64_t
  rng (void)
  {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
  }

  // Sends one command; the second core sees it when the sequence changes.
  std::uint64_t cmd_seq = 0;

  void
  send (std::uint64_t cmd, std::uint64_t arg)
  {
    amp_to_little.w[1] = cmd;
    amp_to_little.w[2] = arg;
    publish (amp_to_little); // data first, in DDR before the sequence
    amp_to_little.w[0] = ++cmd_seq;
    publish (amp_to_little);
  }
} // namespace

int
os_main (int, char*[])
{
  uart::init (board::UART_BAUD);
  out ("\namp-c906l-test on " PORT_BANNER_LONG "\n");

  bool ok = true;

  // 1. The second core's clock and reset state.
  {
    const std::uint32_t div = reg32 (CLK_C906_1);
    const std::uint32_t sel = reg32 (CLK_SEL);
    const std::uint32_t byp = reg32 (CLK_BYP0);
    outf ("  clk_c906_1 0x%08" PRIx32 " (div %" PRIu32 ", src %" PRIu32
          "), clk_sel bit 24 = %" PRIu32 ", bypass 0x%08" PRIx32 "\n",
          div, (div >> 16) & 0x1Fu, (div >> 8) & 3u, (sel >> 24) & 1u, byp);
    outf ("  second core reset line at entry: %s\n",
          (reg32 (RST_C906L) & RST_C906L_BIT) ? "released" : "held");
    std::uint64_t mhcr;
    __asm__ volatile("csrr %0, 0x7c1" : "=r"(mhcr));
    outf ("  main core mhcr 0x%" PRIx64 " (I-cache %s, D-cache %s)\n", mhcr,
          (mhcr & 1u) ? "on" : "off", (mhcr & 2u) ? "on" : "off");
  }

  // 2. Start it.
  hold_in_reset ();
  for (line_t* l : { &amp_to_little, &amp_to_big, &amp_info, &amp_fault })
    {
      for (auto& w : l->w)
        {
          w = 0;
        }
    }
  dcache_call (); // the image and the zeroed lines, in DDR
  const auto entry = reinterpret_cast<std::uintptr_t> (&c906l_entry);
  outf ("  releasing the second core at 0x%08" PRIxPTR "\n", entry);
  const std::uint64_t t_release = clint::now ();
  release_at (entry);

  // 3. Hello.
  if (!wait_for (amp_info, 0, HELLO_MAGIC, 500000))
    {
      out ("  no hello from the second core within 500 ms  FAIL\n");
      ok = false;
    }
  else
    {
      const std::uint64_t t_hello = clint::now ();
      char isa[48];
      misa_letters (amp_info.w[2], isa);
      outf ("  hello after %" PRIu64 " us: mhartid %" PRIu64
            ", misa 0x%" PRIx64 " (%s), mhcr 0x%" PRIx64 " (caches %s)\n",
            (t_hello - t_release) * 1000000u / HZ, amp_info.w[1],
            amp_info.w[2], isa, amp_info.w[3],
            (amp_info.w[3] & 3u) ? "ON: the shared lines may be stale" : "off");
      outf ("  second core mxstatus 0x%" PRIx64 " (after THEADISAEE set)\n",
            amp_info.w[7]);
      if ((amp_info.w[3] & 2u) != 0)
        {
          out ("  the second core's D-cache is on; this test's protocol "
               "needs it off  FAIL\n");
          ok = false;
        }
    }

  // 4. Ping-pong.
  std::uint64_t pings_ok = 0;
  if (ok)
    {
      std::uint64_t worst = 0;
      const std::uint64_t t0 = clint::now ();
      for (unsigned i = 0; i < PINGS; ++i)
        {
          const std::uint64_t v = rng ();
          const std::uint64_t ts = clint::now ();
          send (CMD_PING, v);
          if (!wait_for (amp_to_big, 0, cmd_seq, 10000))
            {
              outf ("  ping %u: no answer within 10 ms  FAIL\n", i);
              fetch (amp_info);
              fetch (amp_to_big);
              outf ("  second core: %" PRIu64 " loops, last sequence read "
                    "%" PRIu64 "; main core sent %" PRIu64
                    "; reply line [0] %" PRIu64 " [1] 0x%" PRIx64 "\n",
                    amp_info.w[5], amp_info.w[6], cmd_seq, amp_to_big.w[0],
                    amp_to_big.w[1]);
              ok = false;
              break;
            }
          const std::uint64_t dt = clint::now () - ts;
          worst = dt > worst ? dt : worst;
          if (amp_to_big.w[1] != ping_answer (v, cmd_seq))
            {
              outf ("  ping %u: answer 0x%" PRIx64 ", want 0x%" PRIx64
                    "  FAIL\n",
                    i, amp_to_big.w[1], ping_answer (v, cmd_seq));
              ok = false;
              break;
            }
          ++pings_ok;
        }
      const std::uint64_t t1 = clint::now ();
      outf ("  ping-pong main -> second -> main: %" PRIu64 "/%u answered, "
            "round trip %" PRIu64 " ns average, %" PRIu64 " ns worst  %s\n",
            pings_ok, PINGS,
            pings_ok ? (t1 - t0) * 1000000000u / HZ / pings_ok : 0,
            worst * 1000000000u / HZ, pings_ok == PINGS ? "ok" : "FAIL");
    }

  // 5. Stream from the second core.
  std::uint64_t streamed_ok = 0;
  if (ok)
    {
      send (CMD_STREAM, STREAM);
      std::uint64_t first_cycle = 0;
      std::uint64_t last_cycle = 0;
      for (std::uint64_t k = 1; k <= STREAM; ++k)
        {
          if (!wait_for (amp_to_big, 4, k, 10000))
            {
              outf ("  stream message %" PRIu64 ": not received within 10 ms"
                    "  FAIL\n",
                    k);
              ok = false;
              break;
            }
          if (amp_to_big.w[5] != stream_payload (k))
            {
              outf ("  stream message %" PRIu64 ": payload 0x%" PRIx64
                    ", want 0x%" PRIx64 "  FAIL\n",
                    k, amp_to_big.w[5], stream_payload (k));
              ok = false;
              break;
            }
          last_cycle = amp_to_big.w[6];
          if (k == 1)
            {
              first_cycle = last_cycle;
            }
          ++streamed_ok;
          amp_to_little.w[3] = k; // acknowledge
          publish (amp_to_little);
        }
      if (ok && !wait_for (amp_to_big, 0, cmd_seq, 10000))
        {
          out ("  stream: no end of stream  FAIL\n");
          ok = false;
        }
      outf ("  stream second -> main: %" PRIu64 "/%u messages, payloads "
            "checked, acknowledged one by one (%" PRIu64
            " second-core cycles)  %s\n",
            streamed_ok, STREAM, last_cycle - first_cycle,
            streamed_ok == STREAM ? "ok" : "FAIL");
    }

  // 6. Stop.
  if (ok)
    {
      send (CMD_STOP, 0);
      if (!wait_for (amp_to_big, 7, DONE_MAGIC, 10000))
        {
          out ("  stop: no confirmation  FAIL\n");
          ok = false;
        }
      else
        {
          const bool counts = amp_to_big.w[2] == PINGS
                              && amp_to_big.w[3] == STREAM;
          outf ("  stop: the second core answered %" PRIu64 " pings and "
                "streamed %" PRIu64 " messages  %s\n",
                amp_to_big.w[2], amp_to_big.w[3], counts ? "ok" : "FAIL");
          ok &= counts;
        }
    }
  if (fault_reported ())
    {
      ok = false;
    }
  hold_in_reset ();
  out ("  second core held in reset again\n");

  if (ok)
    {
      out ("RESULT: PASS (amp-c906l-test)\n");
      hw_result::ok ();
    }
  out ("RESULT: FAIL (amp-c906l-test)\n");
  hw_result::fail ();
  for (;;)
    {
      sysclock.sleep_for (1000);
    }
}
