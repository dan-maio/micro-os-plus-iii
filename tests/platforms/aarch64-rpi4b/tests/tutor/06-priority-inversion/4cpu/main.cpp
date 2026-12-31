/*
 * tutor-06-priority-inversion-4cpu -- lesson 06, four CPUs (see ../README.md). *
 * L (low) locks the mutex and works 20 ms in its critical section, sorting
 * the shared list; once it holds the mutex, H (high) asks for it and M
 * (normal) computes 100 ms without touching it. What decides how long H
 * waits is whether M can run while L holds the mutex:
 *
 *   none     M preempts L: H waits M's 100 ms and the rest of L's section --
 *            the high thread is held up by a medium one (priority inversion);
 *   inherit  L takes H's priority as soon as H blocks: M cannot preempt it,
 *            and H waits at most the rest of one critical section;
 *   protect  L runs at the mutex's ceiling (high) from the moment it locks:
 *            the same bound.
 *
 * With four CPUs the three run first on one core (core 1): the same three
 * results. Then with `none` again, but M moved to core 2: M no longer
 * competes with L for a CPU, and H waits one section without any protocol --
 * on several cores, inversion needs the threads to share a core.
 */

#include "tutor.hpp"
#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("06 priority inversion");

using namespace tutor;
using namespace os::rtos;

static constexpr std::uint32_t seed = 2026;
static constexpr std::uint32_t cs_us = 20000;     // L's critical section: 20 ms
static constexpr std::uint32_t medium_us = 100000; // M's work: 100 ms
// The bounds on the board; under QEMU looser (its cores are not real-time).
static const std::uint32_t slack_us = on_hardware ? 2000 : 20000;

// ---- The shared list: 72 samples in the data segment --------------------------

static constexpr unsigned n_shared = 72;
static sample g_shared[n_shared];
static sample_list g_list;
static mutex* g_mx; // the scenario's mutex

// ---- The three threads ----------------------------------------------------------

struct record
{
  volatile bool locked;      // L holds the mutex
  std::uint32_t l_unlock_us; // L released it
  thread::priority_t l_max;  // the highest priority L ran at while holding it
  thread::priority_t l_own;  // its assigned priority at that moment (µOS++ 8.1)
  unsigned l_sorts;          // the sorts L did in its critical section
  std::uint32_t h_try_us;    // H asked for the mutex
  std::uint32_t h_got_us;    // H got it
  std::uint32_t m_start_us;  // M's work
  std::uint32_t m_end_us;
};
static record g_rec;
static semaphore_counting* g_done;

// L: locks the mutex and works 20 ms in its critical section -- sorting the
// shared list again and again, never blocking.
static void*
low_func (void*)
{
  g_mx->lock ();
  g_rec.locked = true;
  const std::uint32_t t0 = second_timer::now_us ();
  thread::priority_t mx_prio = this_thread::thread ().priority ();
  thread::priority_t own_prio = this_thread::thread ().priority_assigned ();
  while (second_timer::now_us () - t0 < cs_us)
    {
      // Scramble the order a little, then sort it back.
      sample* h = g_list.head;
      if (h != nullptr && h->next != nullptr)
        {
          g_list.head = h->next;
          h->next = nullptr;
          sample* t = g_list.head;
          while (t->next != nullptr)
            t = t->next;
          t->next = h;
        }
      sort_list (g_list);
      ++g_rec.l_sorts;
      const thread::priority_t p = this_thread::thread ().priority ();
      if (p > mx_prio)
        {
          mx_prio = p;
          own_prio = this_thread::thread ().priority_assigned ();
        }
    }
  g_rec.l_max = mx_prio;
  g_rec.l_own = own_prio;
  g_rec.l_unlock_us = second_timer::now_us ();
  g_mx->unlock ();
  g_done->post ();
  return nullptr;
}

// H: asks for the mutex, and is blocked until L releases it.
static void*
high_func (void*)
{
  g_rec.h_try_us = second_timer::now_us ();
  g_mx->lock ();
  g_rec.h_got_us = second_timer::now_us ();
  g_mx->unlock ();
  g_done->post ();
  return nullptr;
}

// M: 100 ms of computing that never touches the mutex.
static void*
medium_func (void*)
{
  g_rec.m_start_us = second_timer::now_us ();
  while (second_timer::now_us () - g_rec.m_start_us < medium_us)
    {
    }
  g_rec.m_end_us = second_timer::now_us ();
  g_done->post ();
  return nullptr;
}

static thread*
spawn (const char* name, thread::func_t f, thread::priority_t prio, int core)
{
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  attr.th_priority = prio;
  if (core >= 0)
    attr.th_cpu_affinity = 1u << core;
  return new thread (name, f, nullptr, attr);
}

static const char*
protocol_name (mutex::protocol_t p)
{
  return p == mutex::protocol::none ? "none" : p == mutex::protocol::inherit ? "inherit" : "protect";
}

static const char*
prio_name (thread::priority_t p)
{
  return p == thread::priority::low ? "low" : p == thread::priority::normal ? "normal"
         : p == thread::priority::high ? "high" : "other";
}

// One scenario: L locks, then H asks while M computes. Returns H's wait in µs.
static std::uint32_t
run (mutex::protocol_t protocol, int core_l, int core_m, int core_h, const char* where)
{
  mutex::attributes attr;
  attr.mx_protocol = protocol;
  attr.mx_priority_ceiling = thread::priority::high; // used by protect
  mutex mx{ "shared", attr };
  g_mx = &mx;
  semaphore_counting done{ "done", 3, 0 };
  g_done = &done;
  g_rec = record{};

  // L first, alone: the main thread (realtime) sleeps until L holds it.
  thread* tl = spawn ("L", low_func, thread::priority::low, core_l);
  while (!g_rec.locked)
    sysclock.sleep_for (1);
  // Then H and M together, while L is in its critical section.
  thread* th = spawn ("H", high_func, thread::priority::high, core_h);
  thread* tm = spawn ("M", medium_func, thread::priority::normal, core_m);
  for (unsigned i = 0; i < 3; ++i)
    done.wait ();
  tl->join ();
  th->join ();
  tm->join ();
  delete tl;
  delete th;
  delete tm;

  const std::uint32_t wait = g_rec.h_got_us - g_rec.h_try_us;
  const bool m_inside = g_rec.m_start_us < g_rec.h_got_us; // M ran while H waited
  console ("  %-8s %-26s H waited %6lu us; L at %s (assigned %s) while holding, %u sorts; M %s\n", protocol_name (protocol),
           where, static_cast<unsigned long> (wait), prio_name (g_rec.l_max), prio_name (g_rec.l_own), g_rec.l_sorts,
           m_inside ? "ran while H waited" : "ran after H");
  return wait;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 06, four CPUs: priority inversion, and the protocols that bound it.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int waited = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", waited, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
  const std::size_t heap0 = heap_bytes ();

  for (unsigned i = 0; i < n_shared; ++i)
    {
      g_shared[i].init (i, generate (seed, i), region::data);
      g_list.push (&g_shared[i]);
    }
  const std::uint32_t want = reference (seed, 0, n_shared).sorted_checksum;

  // The main thread above the three, so that it orchestrates.
  this_thread::thread ().priority (thread::priority::realtime);
  console ("\n-- L (low) holds the mutex %lu ms; H (high) asks for it; M (normal) computes %lu ms\n",
           static_cast<unsigned long> (cs_us / 1000), static_cast<unsigned long> (medium_us / 1000));
  const std::uint32_t bounded = cs_us + slack_us;
  const std::uint32_t w_none = run (mutex::protocol::none, 1, 1, 1, "(all on core 1)");
  const thread::priority_t p_none = g_rec.l_max;
  const thread::priority_t o_none = g_rec.l_own;
  const std::uint32_t w_inh = run (mutex::protocol::inherit, 1, 1, 1, "(all on core 1)");
  const thread::priority_t p_inh = g_rec.l_max;
  const thread::priority_t o_inh = g_rec.l_own;
  const std::uint32_t w_pro = run (mutex::protocol::protect, 1, 1, 1, "(all on core 1)");
  const thread::priority_t p_pro = g_rec.l_max;
  const thread::priority_t o_pro = g_rec.l_own;
  const std::uint32_t w_split = run (mutex::protocol::none, 1, 2, 1, "(M on core 2)");
  const thread::priority_t p_split = g_rec.l_max;
  check (w_none >= medium_us, "none, one core: H waited M's whole %lu ms (priority inversion)",
         static_cast<unsigned long> (medium_us / 1000));
  check (w_inh <= bounded, "inherit, one core: H waited at most one critical section (%lu ms)",
         static_cast<unsigned long> (cs_us / 1000));
  check (w_pro <= bounded, "protect, one core: H waited at most one critical section");
  check (p_none == thread::priority::low && p_inh == thread::priority::high && p_pro == thread::priority::high,
         "L ran at low with none, at high with inherit (H's) and with protect (the ceiling)");
  check (w_split <= bounded, "none, M on another core: H waited at most one critical section");
  check (o_none == thread::priority::low && o_inh == thread::priority::low && o_pro == thread::priority::low,
         "L's assigned priority stayed low throughout: a protocol lends a priority, it does not change it");

  sort_list (g_list);
  check (g_list.count () == n_shared && checksum (g_list) == want,
         "the shared list intact after every scenario (%u samples, checksum exact)", n_shared);
  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("inversion on one core with none, bounded by inherit and protect, gone with M on another core; four CPUs");
}
