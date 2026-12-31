/*
 * capstone.hpp -- the tutorial's capstone (tutor/19-capstone/README.md): an
 * application of the whole course, its sources grouped by domain:
 *
 *   core/       config.hpp (sizes, files, priorities, placement), threads.*
 *               (creating threads where they belong)
 *   data/       samples.* (the four sample sources: .data, a stack, new, a pool)
 *   pipeline/   pipeline.* (one round: producers -> queue -> consumer, checked)
 *   churn/      churn.* (the rounds: threads created and destroyed, baselines)
 *   storage/    storage.* (the card's one owner: the log, the USB file, the
 *               read-back)
 *   usb/        usb_link.* (the DWC2 gadget, its service thread and interrupt),
 *               big_transfer.* (the file transfer protocol)
 *
 * 1cpu/main.cpp and 4cpu/main.cpp are its two entry points; the build's CPU
 * count (OS_USE_SMP_SCHEDULER) decides the rest (core/config.hpp).
 */

#ifndef CAPSTONE_CAPSTONE_HPP_
#define CAPSTONE_CAPSTONE_HPP_

namespace capstone
{
  // The whole application; ends the run with its verdict.
  [[noreturn]] void
  run (void);
} // namespace capstone

#endif /* CAPSTONE_CAPSTONE_HPP_ */
