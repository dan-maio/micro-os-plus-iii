/*
 * churn/churn.cpp -- see churn.hpp.
 */

#include "churn/churn.hpp"
#include "core/config.hpp"
#include "core/threads.hpp"
#include "data/samples.hpp"
#include "pipeline/pipeline.hpp"
#include "sdlog.hpp"
#include "tutor.hpp"

namespace capstone::churn
{
  summary
  run_all (void)
  {
    summary s{};
    const unsigned threads0 = threads::reaped ();
    for (unsigned r = 0; r < rounds; ++r)
      {
        const std::size_t heap0 = tutor::heap_bytes ();
        const pipeline::round_result res = pipeline::run_round (r);
        const std::size_t heap1 = tutor::heap_bytes ();
        const bool clean = heap1 == heap0 && data::pool_in_use () == 0;
        ++s.rounds;
        s.matched += res.matches ? 1 : 0;
        s.clean += clean ? 1 : 0;
        s.misplaced += res.misplaced;
        for (unsigned k = 0; k < producers; ++k)
          s.producer_cores |= 1u << res.producer_core[k];
        // At most 110 bytes: one log line.
        tutor::sdlog::say ("  round %u: %u samples %s, max %ld (id %lu); %u misplaced; heap %s, pool %s; cores %u%u%u%u\n",
                           r, res.received, res.matches ? "as the reference" : "NOT as the reference",
                           static_cast<long> (res.max_value), static_cast<unsigned long> (res.max_id), res.misplaced,
                           heap1 == heap0 ? "back" : "LEAKED", data::pool_in_use () == 0 ? "empty" : "NOT empty",
                           res.producer_core[0], res.producer_core[1], res.producer_core[2], res.producer_core[3]);
      }
    s.threads = threads::reaped () - threads0;
    return s;
  }
} // namespace capstone::churn
