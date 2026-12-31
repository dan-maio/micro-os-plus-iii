/*
 * tutor-16-sd-card-4cpu -- lesson 16, four CPUs (see ../README.md).
 *
 * One logger thread owns the UART and the SD card (tutor/common/sdlog.cpp);
 * every other thread sends it lines through a message queue, and the logger
 * prints them and appends them, 4 KiB at a time, to tests/tutor16.log on the
 * card's FAT32 volume.
 *
 * Part A, the owner above its clients: with the logger at above_normal, each
 * line is printed before the producer's say() returns.
 *
 * Part B, the owner below them: lowered to below_normal, the logger runs only
 * when the producer waits, so a burst fills the queue (64 lines) without
 * waiting, and every further line waits for a slot -- the producer then goes
 * at the logger's pace. Then a quiet half second writes out the buffer.
 *
 * With four CPUs the logger stays on core 0, and part C sends lines from
 * three producers on cores 1-3 at once (from a start line): each producer's
 * lines arrive in its order, mixed with the others'.
 *
 * At the end the log is read back from the card: its size, its CRC-32 and its
 * line count are those written. (The QEMU image has no card: there the lines
 * go to the UART only and the read-back is skipped.)
 */

#define FOUR 1

#include "tutor.hpp"
#include "sdlog.hpp"

#include <atomic>

#if FOUR
#include <smp.hpp>
#include <test-smp-boot.hpp>
#endif

TUTOR_LESSON ("16 sd card");

using namespace tutor;
using namespace os::rtos;
using sdlog::say;

extern "C" unsigned port_cpu_id (void);

static const char* const log_leaf = "tutor16.log";

static constexpr unsigned n_a = 40;  // part A's lines
static constexpr unsigned n_b = 300; // part B's burst

static std::uint32_t
lines (void)
{
  return sdlog::stats ().messages.load ();
}

// The parts' results, printed again on the console once the logger has
// stopped: on the board the logger's lines reach only the UART, the
// console's also the runner's log (semihosting).
static struct
{
  unsigned a_at_once, a_waited, a_us;
  unsigned b_fast, b_fast_us, b_waited, b_slow_us, b_first, b_taken, b_idle;
  unsigned c_lines, c_out_of_order, c_switches, c_waited[4], c_ran_on[4];
} g_sum;

// ---- Part C: three producers on cores 1-3 ------------------------------------

#if FOUR
static constexpr unsigned n_c = 100; // lines per producer

// The start line: the producers wait, busy, until all three exist. Started
// one by one, the first would fill the queue before the next is created --
// the logger, above the main thread on core 0, then keeps core 0 busy.
static std::atomic<bool> g_go{ false };

struct producer_ctx
{
  unsigned core;
  unsigned ran_on;
  unsigned waited;
};

static void*
producer (void* arg)
{
  auto* p = static_cast<producer_ctx*> (arg);
  p->ran_on = port_cpu_id ();
  while (!g_go.load ())
    ;
  for (unsigned i = 0; i < n_c; ++i)
    if (say ("C c%u %03u value %5d\n", p->core, i, static_cast<int> (generate (16 + p->core, i))))
      ++p->waited;
  return nullptr;
}

// What the logger saw of part C's lines, in the order it took them.
static unsigned g_count[4];
static unsigned g_next[4];
static unsigned g_out_of_order = 0;
static unsigned g_switches = 0;
static unsigned g_last = 0;

static void
observe (const char* text, std::size_t len)
{
  if (len < 9 || text[0] != 'C' || text[1] != ' ' || text[2] != 'c')
    return;
  const unsigned core = static_cast<unsigned> (text[3] - '0');
  if (core < 1 || core > 3)
    return;
  const unsigned seq = static_cast<unsigned> ((text[5] - '0') * 100 + (text[6] - '0') * 10 + (text[7] - '0'));
  if (seq != g_next[core])
    ++g_out_of_order;
  g_next[core] = seq + 1;
  ++g_count[core];
  if (g_last != 0 && core != g_last)
    ++g_switches;
  g_last = core;
}
#endif

// ---- The lesson ------------------------------------------------------------------

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 16, %s: one logger thread owns the SD card; the other threads send it lines.\n",
           FOUR ? "four CPUs" : "one CPU");
  print_regions ();

#if FOUR
  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int joined_ms = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", joined_ms, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
#endif

  const std::size_t heap0 = heap_bytes ();

  // ---- The card and its owner.
  console ("\n-- the card: %s\n",
           on_hardware ? "init, mount the FAT32 volume, tests/ ready"
                       : "none in this image (QEMU): the lines go to the UART only");
  if (!sdlog::start (log_leaf, thread::priority::above_normal, 0))
    {
      check (false, "the SD card is ready");
      finish ("");
    }
  const auto& st = sdlog::stats ();
  if (sdlog::has_card ())
    say ("  card ready in %lu ms; every line from now on goes to the UART and to tests/%s\n",
         static_cast<unsigned long> (sdlog::card_start_ms ()), log_leaf);
  else
    say ("  every line from now on goes through the logger, to the UART\n");

  // ---- Part A.
  say ("\n-- part A: the logger (above_normal%s) above the producer: %u lines\n", FOUR ? ", core 0" : "",
       n_a);
  sdlog::sync ();
  {
    unsigned at_once = 0, waited = 0;
    std::uint32_t us = 0;
    for (unsigned i = 0; i < n_a; ++i)
      {
        const std::uint32_t before = lines ();
        const std::uint32_t t0 = second_timer::now_us ();
        if (say ("A %02u value %5d\n", i, static_cast<int> (generate (16, i))))
          ++waited;
        us += second_timer::now_us () - t0;
        if (lines () == before + 1)
          ++at_once;
      }
    say ("  %u of %u lines printed before say () returned, %u waited for a slot; say () took %lu us each\n",
         at_once, n_a, waited, static_cast<unsigned long> (us / n_a));
    g_sum.a_at_once = at_once;
    g_sum.a_waited = waited;
    g_sum.a_us = us / n_a;
    check (at_once == n_a && waited == 0, "above the producer, the logger takes each line at once");
  }

  // ---- Part B.
  say ("\n-- part B: the logger lowered to below_normal; a burst of %u lines into a queue of %u\n", n_b,
       static_cast<unsigned> (sdlog::queue_slots));
  sdlog::sync ();
  {
    sdlog::logger ()->priority (thread::priority::below_normal);
    unsigned waited = 0, first_wait = n_b;
    std::uint32_t taken_when_full = 0, fast_us = 0, slow_us = 0;
    const std::uint32_t before = lines ();
    for (unsigned i = 0; i < n_b; ++i)
      {
        const std::uint32_t t0 = second_timer::now_us ();
        const bool w = say ("B %03u value %5d\n", i, static_cast<int> (generate (16, n_a + i)));
        const std::uint32_t dt = second_timer::now_us () - t0;
        if (w)
          {
            if (waited == 0)
              first_wait = i;
            ++waited;
            slow_us += dt;
          }
        else
          fast_us += dt;
        if (i == sdlog::queue_slots - 1)
          taken_when_full = lines () - before;
      }
    sdlog::logger ()->priority (thread::priority::above_normal);
    sdlog::sync ();
    const unsigned fast = n_b - waited;
    say ("  %u lines queued without waiting (%lu us each), the logger had taken %lu of them;\n", fast,
         static_cast<unsigned long> (fast != 0 ? fast_us / fast : 0), static_cast<unsigned long> (taken_when_full));
    say ("  then %u waited for a slot (%lu us each), from line %u\n", waited,
         static_cast<unsigned long> (waited != 0 ? slow_us / waited : 0), first_wait);
    g_sum.b_fast = fast;
    g_sum.b_fast_us = fast != 0 ? fast_us / fast : 0;
    g_sum.b_waited = waited;
    g_sum.b_slow_us = waited != 0 ? slow_us / waited : 0;
    g_sum.b_first = first_wait;
    g_sum.b_taken = taken_when_full;
    // The logger was already waiting in receive (): the kernel copies the first
    // line straight into its buffer (upstream's #198), without a slot. The
    // queue then takes queue_slots more.
    constexpr unsigned handed_over = 1;
    constexpr unsigned at_once_max = handed_over + sdlog::queue_slots;
    check (first_wait == at_once_max && waited == n_b - at_once_max && taken_when_full == 0,
           "below the producer, %u line goes to the waiting logger and the queue takes %u; then each line waits for a slot",
           handed_over, static_cast<unsigned> (sdlog::queue_slots));

    const std::uint32_t idle0 = st.flushes_idle.load ();
    say ("  one line, then 1200 ms quiet\n");
    sysclock.sleep_for (1200);
    say ("  the buffer was written out %lu time(s) while quiet\n",
         static_cast<unsigned long> (st.flushes_idle.load () - idle0));
    g_sum.b_idle = st.flushes_idle.load () - idle0;
    check (st.flushes_idle.load () == idle0 + 1, "half a second without a line writes out the buffer, once");
  }

#if FOUR
  // ---- Part C.
  say ("\n-- part C: three producers on cores 1-3, %u lines each, at once; the logger on core 0\n", n_c);
  sdlog::sync ();
  {
    sdlog::set_observer (observe);
    producer_ctx ctx[4] = {};
    thread* th[4] = {};
    for (unsigned c = 1; c <= 3; ++c)
      {
        ctx[c].core = c;
        ctx[c].ran_on = 99;
        thread::attributes attr = thread::initializer;
        attr.th_stack_size_bytes = 8 * 1024;
        attr.th_cpu_affinity = 1u << c;
        th[c] = new thread ("producer", producer, &ctx[c], attr);
      }
    g_go.store (true);
    for (unsigned c = 1; c <= 3; ++c)
      {
        th[c]->join ();
        delete th[c];
      }
    sdlog::sync ();
    sdlog::set_observer (nullptr);
    bool cores_ok = true;
    unsigned waited = 0, counted = 0;
    for (unsigned c = 1; c <= 3; ++c)
      {
        cores_ok = cores_ok && ctx[c].ran_on == c;
        waited += ctx[c].waited;
        g_sum.c_waited[c] = ctx[c].waited;
        g_sum.c_ran_on[c] = ctx[c].ran_on;
        counted += g_count[c];
        say ("  producer %u: ran on core %u, %u lines taken, %u waited for a slot\n", c, ctx[c].ran_on, g_count[c],
             ctx[c].waited);
      }
    say ("  %u lines; out of their producer's order: %u; the logger switched producer %u times\n", counted,
         g_out_of_order, g_switches);
    g_sum.c_lines = counted;
    g_sum.c_out_of_order = g_out_of_order;
    g_sum.c_switches = g_switches;
    check (cores_ok, "each producer ran on its core");
    check (counted == 3 * n_c && g_out_of_order == 0, "every line arrived, each producer's in its order");
    check (g_switches > 2, "the lines of the three cores arrived mixed");
    check (waited > 0, "three producers outran the one logger: they waited for slots");
    check (st.cpus.load () == 1u, "the logger ran only on core 0");
  }
#endif

  // ---- The read-back.
  say ("\n-- the log read back\n");
  sdlog::stop (); // from here on, the console
  std::uint32_t on_card = 0, lines_on_card = 0;
  const bool ok = sdlog::verify (on_card, lines_on_card);
  console ("  the parts, again: A %u of %u lines printed before say () returned (%u us each), %u waited;\n",
           g_sum.a_at_once, n_a, g_sum.a_us, g_sum.a_waited);
  console ("  B %u queued at once (%u us each, %u taken meanwhile), then %u waited (%u us each) from line %u;"
           " %u quiet write-out\n",
           g_sum.b_fast, g_sum.b_fast_us, g_sum.b_taken, g_sum.b_waited, g_sum.b_slow_us, g_sum.b_first,
           g_sum.b_idle);
#if FOUR
  console ("  C %u lines, %u out of order, %u producer switches; waited %u / %u / %u on cores %u / %u / %u\n",
           g_sum.c_lines, g_sum.c_out_of_order, g_sum.c_switches, g_sum.c_waited[1], g_sum.c_waited[2],
           g_sum.c_waited[3], g_sum.c_ran_on[1], g_sum.c_ran_on[2], g_sum.c_ran_on[3]);
#endif
  console ("  %lu say () calls, %lu lines, %lu B; written out %lu times: %lu full, %lu quiet, %lu sync; %lu write errors\n",
           static_cast<unsigned long> (st.messages.load ()), static_cast<unsigned long> (st.lines.load ()),
           static_cast<unsigned long> (st.bytes.load ()),
           static_cast<unsigned long> (st.flushes_full.load () + st.flushes_idle.load () + st.flushes_sync.load ()),
           static_cast<unsigned long> (st.flushes_full.load ()), static_cast<unsigned long> (st.flushes_idle.load ()),
           static_cast<unsigned long> (st.flushes_sync.load ()), static_cast<unsigned long> (st.write_errors.load ()));
  check (st.flushes_full.load () >= 1 && st.flushes_sync.load () >= 3,
         "the buffer was written out when full and on every sync");
  if (sdlog::has_card ())
    {
      console ("  tests/%s: %lu B and %lu lines on the card; the longest append took %lu us\n", log_leaf,
               static_cast<unsigned long> (on_card), static_cast<unsigned long> (lines_on_card),
               static_cast<unsigned long> (st.max_flush_us.load ()));
      check (ok && on_card == st.bytes.load () && lines_on_card == st.lines.load (),
             "the log read back: its size, CRC-32 and lines are those written");
    }
  else
    console ("  no card in this image: the read-back is skipped\n");

  const std::size_t heap1 = heap_bytes ();
  // The file system keeps its closed file objects for the next open ().
  const std::size_t kept = sdlog::card_heap_bytes ();
  console ("  heap: %u B before the card, %u B after, %u B of them kept by the file system\n",
           static_cast<unsigned> (heap0), static_cast<unsigned> (heap1), static_cast<unsigned> (kept));
  check (heap1 == heap0 + kept, "the heap is back to its level");

  finish (sdlog::has_card () ? "the SD log verified" : "no SD card in this image");
}
