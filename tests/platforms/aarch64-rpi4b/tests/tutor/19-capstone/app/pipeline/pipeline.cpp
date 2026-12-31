/*
 * pipeline/pipeline.cpp -- see pipeline.hpp.
 */

#include "pipeline/pipeline.hpp"
#include "core/config.hpp"
#include "core/threads.hpp"
#include "data/samples.hpp"
#include "tutor.hpp"

using namespace os::rtos;
using capstone::data::source;

extern "C" unsigned port_cpu_id (void);

namespace capstone::pipeline
{
  namespace
  {
    struct producer_job
    {
      source from;
      std::uint32_t seed;
      std::uint32_t first;  // its first id
      unsigned shortfall;
      unsigned core;
    };

    message_queue_inclusive<tutor::sample*, 32> s_queue{ "samples" };
    semaphore_counting s_release{ "release", producers, 0 };
    thread* s_producer[producers];
    round_result s_result;

    void
    fill (tutor::sample* s, std::uint32_t id, std::uint32_t seed, source from)
    {
      s->init (id, tutor::generate (seed, id), data::region_of (from));
      s->seal ();
    }

    void*
    producer (void* arg)
    {
      auto* j = static_cast<producer_job*> (arg);
      j->core = port_cpu_id ();
      tutor::sample local[per_producer]; // the stack source's samples (2 KiB)
      tutor::sample* mine[per_producer] = {};

      for (unsigned i = 0; i < per_producer; ++i)
        {
          tutor::sample* s = nullptr;
          if (j->from == source::data)
            s = &data::static_samples ()[i];
          else if (j->from == source::stack)
            s = &local[i];
          else
            s = data::take (j->from);
          if (s == nullptr)
            {
              ++j->shortfall;
              s_queue.send (&s); // a hole: the consumer counts on per_round messages
              continue;
            }
          mine[i] = s;
          fill (s, j->first + i, j->seed, j->from);
          s_queue.send (&s);
        }

      // The samples are ours: keep them until the consumer is done.
      s_release.wait ();
      for (unsigned i = 0; i < per_producer; ++i)
        if (mine[i] != nullptr)
          data::give_back (j->from, mine[i]);
      return nullptr;
    }

    // The owner a sample's placement is checked against: for a stack sample,
    // the producer whose stack it is in.
    thread&
    owner_of (const tutor::sample& s)
    {
      const unsigned k = (s.id - first_id) / per_producer;
      return *s_producer[k < producers ? k : 0];
    }

    void*
    consumer (void* arg)
    {
      const auto expected = *static_cast<const unsigned*> (arg);
      round_result& r = s_result;
      r.consumer_core = port_cpu_id ();
      tutor::sample_list list;
      for (unsigned n = 0; n < expected; ++n)
        {
          tutor::sample* s = nullptr;
          s_queue.receive (&s);
          if (s == nullptr)
            continue;
          ++r.received;
          if (!tutor::placed (*s, owner_of (*s)))
            ++r.misplaced;
          list.push (s);
        }
      tutor::sort_list (list);
      const tutor::sample* m = tutor::max_of (list);
      r.checksum = tutor::checksum (list);
      r.max_value = m != nullptr ? m->value : -1;
      r.max_id = m != nullptr ? m->id : 0;
      for (unsigned k = 0; k < producers; ++k)
        s_release.post ();
      return nullptr;
    }
  } // namespace

  round_result
  run_round (unsigned rnd)
  {
    const std::uint32_t seed = seed_base + rnd;
    s_result = round_result{};
    producer_job jobs[producers];
    for (unsigned k = 0; k < producers; ++k)
      jobs[k] = producer_job{ static_cast<source> (k), seed, first_id + k * per_producer, 0, 99 };

    // The producers first (they wait on the queue only when it is full), then
    // the consumer; the main thread, above them all, starts them all.
    for (unsigned k = 0; k < producers; ++k)
      s_producer[k] = threads::spawn ("producer", producer, &jobs[k], prio_worker, core_producer (k));
    static unsigned expected = per_round;
    thread* cons = threads::spawn ("consumer", consumer, &expected, prio_worker, core_consumer);

    threads::reap (cons);
    for (unsigned k = 0; k < producers; ++k)
      threads::reap (s_producer[k]);

    round_result r = s_result;
    for (unsigned k = 0; k < producers; ++k)
      {
        r.shortfall += jobs[k].shortfall;
        r.producer_core[k] = jobs[k].core;
      }
    const tutor::expected want = tutor::reference (seed, first_id, per_round);
    r.want_checksum = want.sorted_checksum;
    r.matches = r.received == per_round && r.checksum == want.sorted_checksum && r.max_value == want.max_value
                && r.max_id == want.max_id;
    return r;
  }
} // namespace capstone::pipeline
