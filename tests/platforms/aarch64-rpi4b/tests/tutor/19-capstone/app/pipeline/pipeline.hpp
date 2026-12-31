/*
 * pipeline/pipeline.hpp -- one round of the capstone's pipeline.
 *
 * Four producers, one per sample source (data/samples.hpp), each make 64
 * samples -- ids and values from the course's generator, seeded per round --
 * and send their addresses through one message queue to a consumer. The
 * consumer checks every sample lies where its source says, links them all
 * into one list, sorts it and takes its maximum, and compares the result with
 * the course's reference. Only then does it release the producers, which own
 * their samples: the stack producer's must outlive the consumer's use, the
 * heap and pool ones are given back by their producer.
 */

#ifndef CAPSTONE_PIPELINE_PIPELINE_HPP_
#define CAPSTONE_PIPELINE_PIPELINE_HPP_

#include <cstdint>

namespace capstone::pipeline
{
  struct round_result
  {
    unsigned received;    // samples taken from the queue
    unsigned misplaced;   // not in their source's region, or seal broken
    unsigned shortfall;   // samples a producer could not get (pool or heap)
    std::uint32_t checksum;
    std::uint32_t want_checksum;
    std::int32_t max_value;
    std::uint32_t max_id;
    bool matches;         // order, checksum and maximum are the reference's
    unsigned producer_core[4];
    unsigned consumer_core;
  };

  // Round r: seed seed_base + r. Creates the five threads, runs them, reaps
  // them.
  round_result
  run_round (unsigned r);
} // namespace capstone::pipeline

#endif /* CAPSTONE_PIPELINE_PIPELINE_HPP_ */
