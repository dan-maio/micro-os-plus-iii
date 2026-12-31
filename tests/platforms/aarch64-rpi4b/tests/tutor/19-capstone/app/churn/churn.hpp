/*
 * churn/churn.hpp -- the capstone's rounds: the pipeline run again and again,
 * its five threads created and destroyed every time, and after every round
 * everything back where it was: the heap at its level, the pool empty.
 */

#ifndef CAPSTONE_CHURN_CHURN_HPP_
#define CAPSTONE_CHURN_CHURN_HPP_

namespace capstone::churn
{
  struct summary
  {
    unsigned rounds;
    unsigned matched;   // rounds whose result was the reference's
    unsigned clean;     // rounds that left the heap and the pool as they were
    unsigned misplaced; // samples, all rounds
    unsigned threads;   // created and destroyed, all rounds
    unsigned producer_cores; // the cores producers ran on (a mask)
  };

  // All the rounds, one line each to the log; the checks through check ().
  summary
  run_all (void);
} // namespace capstone::churn

#endif /* CAPSTONE_CHURN_CHURN_HPP_ */
