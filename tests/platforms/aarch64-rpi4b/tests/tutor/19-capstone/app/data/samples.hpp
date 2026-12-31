/*
 * data/samples.hpp -- where the capstone's samples live: the four sources a
 * producer can take its samples from, each in one of the course's regions.
 *
 *   source::data    a static array (.data: the sample's non-zero initializer)
 *   source::stack   an array on the producer's own stack
 *   source::heap    `new`, one by one
 *   source::pool    a memory pool, its storage on the heap: fixed-size blocks,
 *                   no fragmentation, a count of the blocks in use
 */

#ifndef CAPSTONE_DATA_SAMPLES_HPP_
#define CAPSTONE_DATA_SAMPLES_HPP_

#include "tutor.hpp"
#include "core/config.hpp"

namespace capstone::data
{
  enum class source : unsigned
  {
    data,
    stack,
    heap,
    pool
  };

  const char*
  source_name (source s);

  // The region a source's samples must lie in.
  tutor::region
  region_of (source s);

  // The pool: created once (its storage taken from the heap), then shared by
  // every round; destroyed at the end.
  bool
  pool_create (void);
  void
  pool_destroy (void);
  // Blocks in use.
  std::size_t
  pool_in_use (void);

  // The static array of the `data` source: one producer uses it per round.
  tutor::sample*
  static_samples (void);

  // A sample from the heap or the pool, and back (nullptr when exhausted).
  tutor::sample*
  take (source s);
  void
  give_back (source s, tutor::sample* p);
} // namespace capstone::data

#endif /* CAPSTONE_DATA_SAMPLES_HPP_ */
