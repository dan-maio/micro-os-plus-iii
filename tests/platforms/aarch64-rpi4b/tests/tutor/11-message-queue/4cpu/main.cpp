/*
 * tutor-11-message-queue-4cpu -- lesson 11, four CPUs (see ../README.md).
 *
 * Part A, a three-stage pipeline: `source` sends the sample ids 0 .. 199 to
 * q1, every 20th one urgent (priority 1); `filter` computes each value and
 * sends {id, value} on to q2 with the same priority; `sink`, the slowest,
 * takes them and builds the list. Every id must arrive exactly once, the
 * normal ids in order and the urgent ids in order, and the urgent ones must
 * overtake normal ones that were sent before them.
 *
 * Part B, the semantics: with no receiver, seven messages of priorities 0,
 * 10 and 5 come out highest priority first and in order within one priority;
 * try_send to a full queue and try_receive from an empty one return
 * EWOULDBLOCK; timed_send and timed_receive return ETIMEDOUT after their
 * timeout.
 *
 * Part C, from an interrupt: the second timer's ISR sends 20 messages with
 * try_send, every 2 ms; a waiter receives every one, each within a bound.
 *
 * With four CPUs one stage per core: source on core 1, filter on core 2,
 * sink on core 3; the ISR on core 0 and its waiter on core 2. Every message
 * crosses a core.
 *
 * Part D (µOS++ 8.1): everything that arrives within a frame: receive_until () in a
 * loop ends with the frame; and send_until () on a full queue.
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("11 message queue");

using namespace tutor;
using namespace os::rtos;

extern "C" unsigned port_cpu_id (void);

static constexpr std::uint32_t seed = 2026;

static thread*
spawn (const char* name, thread::func_t f, void* arg, thread::priority_t prio, int core)
{
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  attr.th_priority = prio;
  if (core >= 0)
    attr.th_cpu_affinity = 1u << core;
  return new thread (name, f, arg, attr);
}

static const char*
name_of (result_t r)
{
  return r == result::ok ? "ok" : r == EWOULDBLOCK ? "EWOULDBLOCK" : r == ETIMEDOUT ? "ETIMEDOUT" : "other";
}

// Busy for `us` microseconds, on the System Timer's clock.
static void
spin_us (std::uint32_t us)
{
  const std::uint32_t t0 = second_timer::now_us ();
  while (second_timer::now_us () - t0 < us)
    ;
}

// ---- Part A: source -> q1 -> filter -> q2 -> sink --------------------------

static constexpr unsigned n_ids = 200;
static constexpr unsigned urgent_every = 20;
static constexpr message_queue::priority_t prio_urgent = 1;

struct msg
{
  std::uint32_t id;
  std::int32_t value;
};

// The storage is in the objects (no heap): message_queue_inclusive<T, N>.
static message_queue_inclusive<msg, 4> g_q1{ "q1" };
static message_queue_inclusive<msg, 8> g_q2{ "q2" };

static sample g_items[n_ids]; // the data segment
static sample_list g_received;
static std::uint32_t g_order[n_ids]; // the ids, in the order the sink took them
static unsigned g_n_received = 0;
static unsigned g_core_of[3] = { 99, 99, 99 };

static bool
is_urgent (std::uint32_t id)
{
  return (id % urgent_every) == urgent_every - 1;
}

static void*
source (void*)
{
  g_core_of[0] = port_cpu_id ();
  for (std::uint32_t id = 0; id < n_ids; ++id)
    {
      msg m{ id, 0 };
      g_q1.send (&m, is_urgent (id) ? prio_urgent : message_queue::default_priority);
    }
  return nullptr;
}

static void*
filter (void*)
{
  g_core_of[1] = port_cpu_id ();
  for (unsigned i = 0; i < n_ids; ++i)
    {
      msg m;
      message_queue::priority_t p = 0;
      g_q1.receive (&m, &p);
      m.value = generate (seed, m.id);
      g_q2.send (&m, p); // the priority travels with the message
    }
  return nullptr;
}

static void*
sink (void*)
{
  g_core_of[2] = port_cpu_id ();
  for (unsigned i = 0; i < n_ids; ++i)
    {
      msg m;
      message_queue::priority_t p = 0;
      g_q2.receive (&m, &p);
      spin_us (200); // the slowest stage: the queues fill behind it
      if (m.id < n_ids && g_n_received < n_ids)
        {
          g_order[g_n_received++] = m.id;
          sample& s = g_items[m.id];
          s.init (m.id, m.value, region::data);
          g_received.push (&s);
        }
    }
  return nullptr;
}

// ---- Part C: messages sent from an interrupt ---------------------------------

static constexpr unsigned n_irq = 20;
static constexpr std::uint32_t irq_period_us = 2000;

static message_queue_inclusive<msg, 4> g_qi{ "irq" };
static volatile unsigned g_irq_sent = 0;
static volatile unsigned g_irq_full = 0; // try_send refused (queue full)
static volatile std::uint32_t g_irq_us = 0;
static unsigned g_irq_taken = 0;
static unsigned g_irq_in_order = 0;
static std::uint32_t g_irq_lat_max = 0;
static volatile unsigned g_irq_waiter_core = 99;

static void
on_irq (void*)
{
  if (g_irq_sent < n_irq)
    {
      msg m{ g_irq_sent, 0 };
      g_irq_us = second_timer::now_us ();
      if (g_qi.try_send (&m) == result::ok) // never blocks: allowed in an ISR
        g_irq_sent = g_irq_sent + 1;
      else
        g_irq_full = g_irq_full + 1;
    }
}

static void*
irq_waiter (void*)
{
  g_irq_waiter_core = port_cpu_id ();
  for (unsigned i = 0; i < n_irq; ++i)
    {
      msg m;
      g_qi.receive (&m);
      const std::uint32_t lat = second_timer::now_us () - g_irq_us;
      g_irq_lat_max = lat > g_irq_lat_max ? lat : g_irq_lat_max;
      if (m.id == i)
        ++g_irq_in_order;
      ++g_irq_taken;
    }
  return nullptr;
}

// A deadline is met to the tick on the board; QEMU's cores are not real-time.
static constexpr clock::duration_t late_max = on_hardware ? 1 : 10;

// ---- Part D: everything that arrives within a frame -----------------------------

static message_queue_inclusive<msg, 4> g_qf{ "frame" };

static void*
every_4 (void*)
{
  for (std::uint32_t i = 0; i < 15; ++i)
    {
      sysclock.sleep_for (4);
      msg m{ i, 0 };
      g_qf.try_send (&m); // refused when full: nobody receives after the frame
    }
  return nullptr;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 11, four CPUs: message queues, priorities, timed send and receive, a send from an ISR.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int joined_ms = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", joined_ms, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);

  const std::size_t heap0 = heap_bytes ();
  const std::uint32_t lat_bound_us = on_hardware ? 1000 : 20000;

  // ---- Part A.
  console ("\n-- part A: source (core 1) -> q1 (4) -> filter (core 2) -> q2 (8) -> sink (core 3), %u ids, every %uth "
           "urgent\n",
           n_ids, urgent_every);
  {
    thread* ts = spawn ("source", source, nullptr, thread::priority::above_normal, 1);
    thread* tf = spawn ("filter", filter, nullptr, thread::priority::normal, 2);
    thread* tk = spawn ("sink", sink, nullptr, thread::priority::below_normal, 3);
    ts->join ();
    tf->join ();
    tk->join ();
    delete ts;
    delete tf;
    delete tk;
  }
  bool once = (g_n_received == n_ids);
  bool seen[n_ids] = {};
  for (unsigned i = 0; i < g_n_received; ++i)
    {
      if (seen[g_order[i]])
        once = false;
      seen[g_order[i]] = true;
    }
  bool normal_ordered = true, urgent_ordered = true;
  std::int64_t last_normal = -1, last_urgent = -1;
  unsigned overtakes = 0; // urgent ids taken before a smaller normal id
  for (unsigned i = 0; i < g_n_received; ++i)
    {
      const std::uint32_t id = g_order[i];
      if (is_urgent (id))
        {
          if (static_cast<std::int64_t> (id) <= last_urgent)
            urgent_ordered = false;
          last_urgent = id;
          if (static_cast<std::int64_t> (id) > last_normal + 1)
            ++overtakes; // some normal id below it had not been taken yet
        }
      else
        {
          if (static_cast<std::int64_t> (id) <= last_normal)
            normal_ordered = false;
          last_normal = id;
        }
    }
  sort_list (g_received);
  const expected e = reference (seed, 0, n_ids);
  console ("  received %u; urgent ids taken ahead of waiting normal ones: %u of %u; first ids taken: %lu %lu %lu "
           "%lu %lu %lu %lu %lu\n",
           g_n_received, overtakes, n_ids / urgent_every, static_cast<unsigned long> (g_order[0]),
           static_cast<unsigned long> (g_order[1]), static_cast<unsigned long> (g_order[2]),
           static_cast<unsigned long> (g_order[3]), static_cast<unsigned long> (g_order[4]),
           static_cast<unsigned long> (g_order[5]), static_cast<unsigned long> (g_order[6]),
           static_cast<unsigned long> (g_order[7]));
  check (once, "every id arrived exactly once (%u)", n_ids);
  check (normal_ordered && urgent_ordered, "normal ids in order, urgent ids in order (FIFO within a priority)");
  check (overtakes >= 1, "urgent messages overtook normal ones sent before them");
  check (g_core_of[0] == 1 && g_core_of[1] == 2 && g_core_of[2] == 3, "one stage per core: source 1, filter 2, sink 3");
  check (checksum (g_received) == e.sorted_checksum, "the values' sorted checksum equals the reference (%08lx)",
         static_cast<unsigned long> (e.sorted_checksum));

  // ---- Part B.
  console ("\n-- part B: priorities with no receiver; full, empty, timeouts\n");
  {
    message_queue_inclusive<msg, 8> q{ "b" };
    const struct
    {
      std::uint32_t id;
      message_queue::priority_t prio;
    } sent[] = { { 1, 0 }, { 2, 0 }, { 3, 0 }, { 100, 10 }, { 4, 0 }, { 101, 10 }, { 50, 5 } };
    for (auto& s : sent)
      {
        msg m{ s.id, 0 };
        q.send (&m, s.prio);
      }
    const unsigned n_queued = q.length ();
    const std::uint32_t want[] = { 100, 101, 50, 1, 2, 3, 4 };
    bool by_prio = true;
    std::uint32_t got_ids[7] = {};
    for (unsigned i = 0; i < 7; ++i)
      {
        msg m{ 0, 0 };
        q.receive (&m);
        got_ids[i] = m.id;
        if (m.id != want[i])
          by_prio = false;
      }
    console ("  sent 1 2 3 (p0) 100 (p10) 4 (p0) 101 (p10) 50 (p5); %u queued; received %lu %lu %lu %lu %lu %lu %lu\n",
             n_queued, static_cast<unsigned long> (got_ids[0]), static_cast<unsigned long> (got_ids[1]),
             static_cast<unsigned long> (got_ids[2]), static_cast<unsigned long> (got_ids[3]),
             static_cast<unsigned long> (got_ids[4]), static_cast<unsigned long> (got_ids[5]),
             static_cast<unsigned long> (got_ids[6]));
    check (n_queued == 7 && by_prio, "highest priority first, FIFO within one priority");

    msg m{ 0, 0 };
    const result_t r_empty = q.try_receive (&m);
    clock::timestamp_t t0 = sysclock.now ();
    const result_t r_tr = q.timed_receive (&m, 10);
    const clock::timestamp_t w_tr = sysclock.now () - t0;
    for (unsigned i = 0; i < q.capacity (); ++i)
      q.send (&m);
    const result_t r_full = q.try_send (&m);
    t0 = sysclock.now ();
    const result_t r_ts = q.timed_send (&m, 10);
    const clock::timestamp_t w_ts = sysclock.now () - t0;
    console ("  empty: try_receive %s, timed_receive(10) %s after %lu ticks; full (%u of %u): try_send %s, "
             "timed_send(10) %s after %lu ticks\n",
             name_of (r_empty), name_of (r_tr), static_cast<unsigned long> (w_tr), static_cast<unsigned> (q.length ()),
             static_cast<unsigned> (q.capacity ()), name_of (r_full), name_of (r_ts), static_cast<unsigned long> (w_ts));
    check (r_empty == EWOULDBLOCK && r_full == EWOULDBLOCK, "try_receive on empty and try_send on full: EWOULDBLOCK");
    check (r_tr == ETIMEDOUT && w_tr >= 10 && w_tr <= 10 + late_max && r_ts == ETIMEDOUT && w_ts >= 10 && w_ts <= 10 + late_max,
           "timed_receive and timed_send: ETIMEDOUT after 10 ticks");
  }

  // ---- Part C.
  console ("\n-- part C: the second timer's ISR sends %u messages with try_send, every %lu us, ISR on core 0, waiter on "
           "core 2\n",
           n_irq,
           static_cast<unsigned long> (irq_period_us));
  {
    thread* tw = spawn ("waiter", irq_waiter, nullptr, thread::priority::high, 2);
    second_timer::start (irq_period_us, on_irq, nullptr); // on this core, core 0
    tw->join ();
    second_timer::stop ();
    delete tw;
  }
  console ("  sent %u (refused %u), taken %u, in order %u; ISR on core mask %lx, waiter on core %u; ISR -> waiter max "
           "%lu us\n",
           g_irq_sent, g_irq_full, g_irq_taken, g_irq_in_order, static_cast<unsigned long> (second_timer::cpus_seen ()),
           g_irq_waiter_core, static_cast<unsigned long> (g_irq_lat_max));
  check (g_irq_taken == n_irq && g_irq_sent == n_irq && g_irq_in_order == n_irq,
         "every message sent by the ISR taken, in order (%u)", n_irq);
  check (g_irq_lat_max <= lat_bound_us, "each within %lu us of its interrupt", static_cast<unsigned long> (lat_bound_us));
  check (second_timer::cpus_seen () == 1u && g_irq_waiter_core == 2,
         "the ISR on core 0, the waiter woken on core 2 (cross-core)");

  // ---- Part D: receive_until () and send_until () (µOS++ 8.1).
  console ("\n-- part D: a frame of 30 ticks, a message every 4: take what arrives, stop at the end of the frame\n");
  {
    thread* t = spawn ("every4", every_4, nullptr, thread::priority::above_normal, 1);
    const clock::timestamp_t t0 = sysclock.now ();
    const clock::timestamp_t frame_end = t0 + 30;
    unsigned n = 0, in_order = 0;
    msg m;
    while (g_qf.receive_until (&m, frame_end) == result::ok)
      {
        if (m.id == n)
          ++in_order;
        ++n;
      }
    const clock::timestamp_t took = sysclock.now () - t0;
    t->join ();
    delete t;
    console ("  %u messages in the frame, which took %lu ticks\n", n, static_cast<unsigned long> (took));
    check (took >= 30 && took - 30 <= late_max, "receive_until: the frame ends on time, though messages keep coming");
    check (!on_hardware || (n >= 5 && n <= 9 && in_order == n), "the messages of the frame, in order (about 7)");

    while (g_qf.try_send (&m) == result::ok)
      ; // fill it
    const clock::timestamp_t t1 = sysclock.now ();
    const result_t rs = g_qf.send_until (&m, t1 + 10);
    const clock::timestamp_t at = sysclock.now () - t1;
    console ("  full: send_until (now + 10) %s after %lu ticks\n", name_of (rs), static_cast<unsigned long> (at));
    check (rs == ETIMEDOUT && at >= 10 && at - 10 <= late_max, "send_until on a full queue: ETIMEDOUT at the deadline");
  }

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("3-stage pipeline, one stage per core: every id once, in order per priority, urgent ones overtake; "
          "priorities, timeouts; ISR messages taken across cores; four CPUs");
}
