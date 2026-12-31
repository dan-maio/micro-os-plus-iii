/*
 * network.cpp -- lesson 21: a TCP service with one owner of the network and
 * several workers.
 *
 *   client --TCP--> owner --g_jobs--> worker (3 of them)
 *   client <--TCP-- owner <-g_replies- worker
 *
 * lwIP is built without an operating system (NO_SYS): it has no locks, and
 * may be called by one thread only. That thread is `owner`: it polls the
 * Ethernet controller, runs lwIP and holds every connection. The workers never
 * see a connection, only messages; the owner never computes.
 *
 * A request is 8 bytes, two 32-bit numbers in network order: a seed and a
 * count n (1 .. 64). The answer is 16: the seed, then the checksum, the maximum
 * and the maximum's id of the n samples of that seed, sorted -- the work of
 * every lesson. One request at a time on a connection.
 *
 * Under QEMU there is no wire: the same owner, queues and workers serve
 * clients it plays itself, and checks the answers against reference ().
 */

#include "network.hpp"
#include "tutor.hpp"

#include <cstring>

#if defined(OS_USE_SMP_SCHEDULER)
#include <smp.hpp>
#include <test-smp-boot.hpp>
#endif

#if defined(HW_BUILD)
#include "eth_app.hpp"
#include "net.hpp"
#include "semihosting.hpp"
#include "lwip/def.h"
#include "lwip/tcp.h"
#include <cstdio>

#ifndef ETH_TEST_STATIC_IP
#define ETH_TEST_STATIC_IP ""
#endif
#ifndef ETH_TEST_GATEWAY
#define ETH_TEST_GATEWAY ""
#endif
#endif

extern "C" unsigned port_cpu_id (void);

using namespace tutor;
using namespace os::rtos;

namespace
{
#if defined(OS_USE_SMP_SCHEDULER)
  constexpr bool four = true;
#else
  constexpr bool four = false;
#endif

  // What the client (host/tutor_net_host.py) does, too.
  constexpr unsigned n_clients = 4;     // that work
  constexpr unsigned per_client = 25;   // requests each
  constexpr unsigned n_requests = n_clients * per_client;
  constexpr unsigned n_silent = 1;      // connects and says nothing
  constexpr std::uint32_t max_samples = 64;

  constexpr unsigned n_workers = 3;
  constexpr unsigned n_slots = n_clients + n_silent;
  constexpr clock::duration_t poll_ticks = 2;
  constexpr clock::duration_t silent_ticks = 2000;   // then it is closed
  constexpr clock::duration_t give_up_ticks = 60000; // nobody came

  // ---- The messages ---------------------------------------------------------
  // They name a connection by slot and serial number, not by pointer: it may
  // be gone, and its slot in use again, before the answer is ready.

  struct job
  {
    std::uint32_t slot;
    std::uint32_t serial;
    std::uint32_t seed;
    std::uint32_t n; // 0: the worker returns
  };

  struct reply
  {
    std::uint32_t slot;
    std::uint32_t serial;
    std::uint32_t seed;
    std::uint32_t checksum;
    std::int32_t max_value;
    std::uint32_t max_id;
  };

  // At most one request per connection is in the works, so with a place for
  // every connection the owner's try_send () always succeeds: it never waits
  // for a worker.
  message_queue_inclusive<job, n_slots + n_workers> g_jobs{ "jobs" };
  message_queue_inclusive<reply, n_slots> g_replies{ "replies" };

  // ---- The workers ------------------------------------------------------------

  unsigned g_done_by[n_workers];
  unsigned g_core_of[n_workers];

  void*
  worker (void* arg)
  {
    const auto w = reinterpret_cast<std::uintptr_t> (arg);
    g_core_of[w] = port_cpu_id ();
    for (;;)
      {
        job j;
        g_jobs.receive (&j);
        if (j.n == 0)
          return nullptr;
        sample s[max_samples]; // on this thread's stack
        sample_list list;
        for (std::uint32_t i = 0; i < j.n; ++i)
          {
            s[i].init (i, generate (j.seed, i), region::stack);
            list.push (&s[i]);
          }
        sort_list (list);
        const sample* m = max_of (list);
        const reply r{ j.slot, j.serial, j.seed, checksum (list), m->value, m->id };
        ++g_done_by[w];
        g_replies.send (&r);
      }
  }

  // ---- The connections: only the owner touches them ---------------------------

  struct connection
  {
    std::uint32_t serial;
    void* pcb; // lwIP's; nullptr for a client played under QEMU
    std::uint8_t in[8];
    unsigned filled;
    bool busy;        // its request is with a worker
    bool peer_closed; // nothing more will come
    clock::timestamp_t heard_at;
    std::uint32_t asked_us;
    unsigned served;
  };

  memory_pool_inclusive<connection, n_slots> g_pool{ "connections" };
  connection* g_slot[n_slots];
  std::uint32_t g_serial = 0;

  unsigned g_accepted = 0;
  unsigned g_refused = 0; // no free connection
  unsigned g_served = 0;
  unsigned g_bad = 0; // requests against the protocol
  unsigned g_stale = 0; // answers whose connection had gone
  unsigned g_silent_closed = 0;
  unsigned g_most = 0; // connections at once
  unsigned g_queue_full = 0;
  std::uint32_t g_longest_us = 0; // from a request to its answer
  clock::timestamp_t g_last_event = 0;

  int
  open_connection (void* pcb)
  {
    connection* c = g_pool.try_alloc (); // the owner never waits here either
    if (c == nullptr)
      {
        ++g_refused;
        return -1;
      }
    *c = connection{};
    c->serial = ++g_serial;
    c->pcb = pcb;
    c->heard_at = g_last_event = sysclock.now ();
    ++g_accepted;
    for (unsigned i = 0; i < n_slots; ++i)
      if (g_slot[i] == nullptr)
        {
          g_slot[i] = c;
          if (g_pool.count () > g_most)
            g_most = static_cast<unsigned> (g_pool.count ());
          return static_cast<int> (i);
        }
    return -1; // cannot be: a slot for every block
  }

  void
  release (unsigned slot)
  {
    connection* c = g_slot[slot];
    g_slot[slot] = nullptr;
    g_pool.free (c);
    g_last_event = sysclock.now ();
  }

  std::uint32_t
  get32 (const std::uint8_t* p)
  {
    return (std::uint32_t{ p[0] } << 24) | (std::uint32_t{ p[1] } << 16) | (std::uint32_t{ p[2] } << 8) | p[3];
  }

  void
  put32 (std::uint8_t* p, std::uint32_t v)
  {
    for (int i = 0; i < 4; ++i)
      p[i] = static_cast<std::uint8_t> (v >> (24 - 8 * i));
  }

  // Bytes of a connection, as TCP gives them: in pieces of any size. False when
  // they are not a request.
  bool
  take_bytes (unsigned slot, const std::uint8_t* data, std::size_t size)
  {
    connection& c = *g_slot[slot];
    c.heard_at = g_last_event = sysclock.now ();
    for (std::size_t i = 0; i < size; ++i)
      {
        if (c.busy)
          return false; // a second request before the answer
        c.in[c.filled++] = data[i];
        if (c.filled < sizeof (c.in))
          continue;
        c.filled = 0;
        const job j{ slot, c.serial, get32 (c.in), get32 (c.in + 4) };
        if (j.n == 0 || j.n > max_samples)
          return false;
        c.busy = true;
        c.asked_us = second_timer::now_us ();
        if (g_jobs.try_send (&j) != result::ok)
          {
            ++g_queue_full;
            return false;
          }
      }
    return true;
  }

  // ---- The wire: lwIP on the board, played clients under QEMU -------------------

  void
  close_connection (unsigned slot);
  void
  transmit (unsigned slot, const reply& r);

#if defined(HW_BUILD)

  // The slot travels as lwIP's callback argument.
  void*
  as_arg (unsigned slot)
  {
    return reinterpret_cast<void*> (static_cast<std::uintptr_t> (slot));
  }
  unsigned
  as_slot (void* arg)
  {
    return static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  }

  bool g_aborted = false; // the last close_connection () had to abort

  void
  close_connection (unsigned slot)
  {
    auto* pcb = static_cast<tcp_pcb*> (g_slot[slot]->pcb);
    tcp_arg (pcb, nullptr);
    tcp_recv (pcb, nullptr);
    tcp_err (pcb, nullptr);
    g_aborted = tcp_close (pcb) != ERR_OK;
    if (g_aborted)
      tcp_abort (pcb);
    release (slot);
  }

  void
  transmit (unsigned slot, const reply& r)
  {
    std::uint8_t out[16];
    put32 (out, r.seed);
    put32 (out + 4, r.checksum);
    put32 (out + 8, static_cast<std::uint32_t> (r.max_value));
    put32 (out + 12, r.max_id);
    auto* pcb = static_cast<tcp_pcb*> (g_slot[slot]->pcb);
    if (tcp_write (pcb, out, sizeof (out), TCP_WRITE_FLAG_COPY) != ERR_OK || tcp_output (pcb) != ERR_OK)
      {
        ++g_bad;
        close_connection (slot);
      }
  }

  err_t
  on_received (void* arg, tcp_pcb* pcb, pbuf* p, err_t)
  {
    const unsigned slot = as_slot (arg);
    bool keep = true;
    if (p == nullptr) // the client has finished
      {
        g_slot[slot]->peer_closed = true;
        keep = g_slot[slot]->busy; // the answer is still to be sent
      }
    else
      {
        for (pbuf* q = p; q != nullptr && keep; q = q->next)
          keep = take_bytes (slot, static_cast<const std::uint8_t*> (q->payload), q->len);
        if (!keep)
          ++g_bad;
        tcp_recved (pcb, p->tot_len);
        pbuf_free (p);
      }
    if (!keep)
      {
        close_connection (slot);
        return g_aborted ? ERR_ABRT : ERR_OK;
      }
    return ERR_OK;
  }

  void
  on_error (void* arg, err_t)
  {
    release (as_slot (arg)); // lwIP has freed the pcb already
  }

  err_t
  on_accept (void*, tcp_pcb* pcb, err_t e)
  {
    if (e != ERR_OK || pcb == nullptr)
      return ERR_VAL;
    const int slot = open_connection (pcb);
    if (slot < 0)
      {
        tcp_abort (pcb);
        return ERR_ABRT;
      }
    tcp_arg (pcb, as_arg (static_cast<unsigned> (slot)));
    tcp_recv (pcb, on_received);
    tcp_err (pcb, on_error);
    tcp_nagle_disable (pcb); // small answers, at once
    return ERR_OK;
  }

  constexpr std::uint16_t service_port = 7021;
  tcp_pcb* g_listener = nullptr;

  bool
  wire_start (void)
  {
    const auto up = rpi4b::eth_app::bring_up (ETH_TEST_STATIC_IP, ETH_TEST_GATEWAY);
    if (!up.address)
      return false;
    tcp_pcb* pcb = tcp_new ();
    if (pcb == nullptr || tcp_bind (pcb, IP_ANY_TYPE, service_port) != ERR_OK)
      return false;
    g_listener = tcp_listen (pcb);
    if (g_listener == nullptr)
      return false;
    tcp_accept (g_listener, on_accept);
    return true;
  }

  void
  wire_poll (void)
  {
    rpi4b::net::poll ();
  }

  void
  wire_stop (void)
  {
    if (g_listener != nullptr)
      tcp_close (g_listener);
    rpi4b::eth_app::serve_for (200); // the last acknowledgements
  }

#else

  unsigned g_wrong = 0;

  void
  ask (unsigned slot)
  {
    const connection& c = *g_slot[slot];
    std::uint8_t b[8];
    put32 (b, c.serial * 1000 + c.served);
    put32 (b + 4, 1 + (c.serial * 7 + c.served * 5) % max_samples);
    take_bytes (slot, b, 3); // in two pieces, as TCP may do
    take_bytes (slot, b + 3, 5);
  }

  void
  close_connection (unsigned slot)
  {
    release (slot);
  }

  void
  transmit (unsigned slot, const reply& r)
  {
    const connection& c = *g_slot[slot];
    const std::uint32_t n = 1 + (c.serial * 7 + (c.served - 1) * 5) % max_samples;
    const expected e = reference (r.seed, 0, n);
    if (r.checksum != e.sorted_checksum || r.max_value != e.max_value || r.max_id != e.max_id)
      ++g_wrong;
    if (c.served == per_client)
      close_connection (slot);
    else
      ask (slot);
  }

  bool
  wire_start (void)
  {
    for (unsigned i = 0; i < n_clients + n_silent; ++i)
      {
        const int slot = open_connection (nullptr);
        if (slot >= 0 && i < n_clients)
          ask (static_cast<unsigned> (slot));
      }
    return true;
  }

  void
  wire_poll (void)
  {
  }

  void
  wire_stop (void)
  {
  }

#endif

  // ---- The owner ------------------------------------------------------------------

  semaphore_binary g_up{ "up", 0 };
  volatile bool g_wire_ok = false;
  volatile bool g_timed_out = false;
  unsigned g_owner_core = 99;
  unsigned g_late_polls = 0;

  void
  answer (const reply& r)
  {
    connection* c = g_slot[r.slot];
    if (c == nullptr || c->serial != r.serial)
      {
        ++g_stale;
        return;
      }
    const std::uint32_t us = second_timer::now_us () - c->asked_us;
    g_longest_us = us > g_longest_us ? us : g_longest_us;
    c->busy = false;
    c->heard_at = g_last_event = sysclock.now ();
    ++c->served;
    ++g_served;
    const bool last = c->peer_closed;
    transmit (r.slot, r); // may close it
    if (last && g_slot[r.slot] != nullptr && g_slot[r.slot]->serial == r.serial)
      close_connection (r.slot);
  }

  void*
  owner (void*)
  {
    g_owner_core = port_cpu_id ();
    g_wire_ok = wire_start ();
    g_last_event = sysclock.now ();
    g_up.post ();
    if (!g_wire_ok)
      return nullptr;

    clock::timestamp_t next = sysclock.now ();
    while (g_served < n_requests || g_silent_closed < n_silent || g_pool.count () != 0)
      {
        // Two things to wait for, the workers and the wire. An answer ends the
        // wait at once; the wire is looked at every 2 ticks, on an absolute
        // time, so that answers do not put it off.
        next += poll_ticks;
        reply r;
        while (g_replies.receive_until (&r, next) == result::ok)
          {
            answer (r);
            if (sysclock.now () >= next)
              break; // many answers: the wire's turn all the same
          }
        wire_poll ();

        const clock::timestamp_t now = sysclock.now ();
        if (now > next + poll_ticks)
          {
            ++g_late_polls;
            next = now; // do not catch up with a burst of polls
          }
        for (unsigned i = 0; i < n_slots; ++i)
          if (g_slot[i] != nullptr && !g_slot[i]->busy && now - g_slot[i]->heard_at >= silent_ticks)
            {
              ++g_silent_closed;
              close_connection (i);
            }
        if (now - g_last_event >= give_up_ticks)
          {
            g_timed_out = true;
            for (unsigned i = 0; i < n_slots; ++i)
              if (g_slot[i] != nullptr)
                close_connection (i);
            break;
          }
      }
    wire_stop ();
    return nullptr;
  }

  thread*
  spawn (const char* name, thread::func_t f, void* arg, thread::priority_t prio, std::size_t stack,
         [[maybe_unused]] unsigned core)
  {
    thread::attributes attr = thread::initializer;
    attr.th_stack_size_bytes = stack;
    attr.th_priority = prio;
#if defined(OS_USE_SMP_SCHEDULER)
    attr.th_cpu_affinity = 1u << core;
#endif
    return new thread (name, f, arg, attr);
  }
} // namespace

namespace lesson21
{
  void
  run (void)
  {
    (void)interrupts::uncritical_section::enter ();
    console ("Lesson 21, %s: a TCP service: one owner of the network, %u workers.\n",
             four ? "four CPUs" : "one CPU", n_workers);
    print_regions ();

#if defined(OS_USE_SMP_SCHEDULER)
    // ---- Release cores 1-3 (as in lesson 01).
    smp_install_boot_threads ();
    smp::start_secondary_cores ();
    const int waited = test_wait_secondaries (3000);
    console ("  cores joined after %d ms: %s\n", waited, test_join_summary ());
    check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
#endif

    const std::size_t heap0 = heap_bytes ();

    // The owner above the workers: the wire does not wait for the computing.
    thread* th_owner = spawn ("owner", owner, nullptr, thread::priority::above_normal, 32 * 1024, 1);
    thread* th[n_workers];
    for (std::uintptr_t w = 0; w < n_workers; ++w)
      th[w] = spawn ("worker", worker, reinterpret_cast<void*> (w), thread::priority::normal, 16 * 1024,
                     w == 2 ? 0 : static_cast<unsigned> (w) + 2);

    g_up.wait ();
#if defined(HW_BUILD)
    if (g_wire_ok)
      {
        // To the runner as well as the console: host/run.sh reads it there. From
        // the main thread, on core 0 (see uart.hpp).
        const std::uint32_t ip = rpi4b::net::address ();
        char line[80];
        std::snprintf (line, sizeof (line), "TCP service ready at %u.%u.%u.%u:%u\n", static_cast<unsigned> (ip >> 24),
                       static_cast<unsigned> ((ip >> 16) & 0xff), static_cast<unsigned> ((ip >> 8) & 0xff),
                       static_cast<unsigned> (ip & 0xff), static_cast<unsigned> (service_port));
        console ("%s", line);
        semihosting::write_str (line);
      }
    check (g_wire_ok, "the Ethernet link is up, with an address%s%s", g_wire_ok ? "" : ": ",
           g_wire_ok ? "" : rpi4b::eth_app::failure_detail ());
#else
    console ("  no Ethernet under QEMU: the owner plays the clients itself\n");
#endif

    th_owner->join ();
    delete th_owner;
    const job stop{ 0, 0, 0, 0 };
    for (unsigned w = 0; w < n_workers; ++w)
      g_jobs.send (&stop);
    for (auto* t : th)
      {
        t->join ();
        delete t;
      }

    if (g_wire_ok)
      {
        console ("\n-- %u connections (%u at once), %u requests answered, the longest in %lu us\n", g_accepted, g_most,
                 g_served, static_cast<unsigned long> (g_longest_us));
        console ("  by the workers: %u %u %u, on cores %u %u %u; the owner on core %u, %u late polls\n", g_done_by[0],
                 g_done_by[1], g_done_by[2], g_core_of[0], g_core_of[1], g_core_of[2], g_owner_core, g_late_polls);
        check (!g_timed_out, "the clients came (at most %u s without one)", give_up_ticks / 1000);
        check (g_served == n_requests, "every request answered (%u)", n_requests);
        check (g_bad == 0 && g_refused == 0 && g_stale == 0 && g_queue_full == 0,
               "none against the protocol, refused, lost or left without a place in the queue");
        check (g_silent_closed == n_silent, "the silent client closed after %u ms", silent_ticks);
        check (g_done_by[0] + g_done_by[1] + g_done_by[2] == n_requests, "every request computed once");
        check (g_most <= n_slots && g_pool.count () == 0, "every connection back in the pool");
#if !defined(HW_BUILD)
        check (g_wrong == 0, "every answer equal to the reference");
#endif
        if (four)
          check (g_owner_core == 1 && g_core_of[0] == 2 && g_core_of[1] == 3 && g_core_of[2] == 0,
                 "the network on core 1, the workers on cores 2, 3 and 0");
      }

    check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
    finish (on_hardware ? (four ? "a TCP service over Ethernet: one owner, three workers; four CPUs"
                                : "a TCP service over Ethernet: one owner, three workers; one CPU")
                        : (four ? "one owner, three workers; no Ethernet under QEMU; four CPUs"
                                : "one owner, three workers; no Ethernet under QEMU; one CPU"));
  }
} // namespace lesson21
