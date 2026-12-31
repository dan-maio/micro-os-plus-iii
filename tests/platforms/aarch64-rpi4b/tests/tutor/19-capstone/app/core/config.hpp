/*
 * core/config.hpp -- the capstone's numbers, in one place: how much work, which
 * files, which priorities, and where each kind of thread runs for the build's
 * CPU count.
 */

#ifndef CAPSTONE_CORE_CONFIG_HPP_
#define CAPSTONE_CORE_CONFIG_HPP_

#include <cmsis-plus/rtos/os.h>

#include <cstdint>

namespace capstone
{
#if defined(OS_USE_SMP_SCHEDULER)
  inline constexpr unsigned ncpu = OS_NCPU;
#else
  inline constexpr unsigned ncpu = 1;
#endif
  inline constexpr bool four = ncpu > 1;

  // ---- The churn: rounds of a producer/consumer pipeline.
  inline constexpr unsigned rounds = 8;
  inline constexpr unsigned producers = 4; // one per sample source
  inline constexpr unsigned per_producer = 64;
  inline constexpr unsigned per_round = producers * per_producer;
  inline constexpr std::uint32_t first_id = 1;
  inline constexpr std::uint32_t seed_base = 1900; // round r: seed_base + r

  // ---- The files on the card (tests/, 8.3 names).
  inline constexpr const char* log_leaf = "tutor19.log";
  inline constexpr const char* usb_leaf = "usbfile.bin";

  // ---- The USB transfer: how long the application waits for the host.
  inline constexpr unsigned usb_wait_s = 100;

  // ---- Priorities: the USB service above the card's owner, which is above
  // the main thread, which is above the workers (lesson 17: it starts them).
  inline constexpr os::rtos::thread::priority_t prio_usb = os::rtos::thread::priority::high;
  inline constexpr os::rtos::thread::priority_t prio_logger = os::rtos::thread::priority::above_normal;
  inline constexpr os::rtos::thread::priority_t prio_worker = os::rtos::thread::priority::below_normal;

  // ---- Placement (four CPUs): the devices' owners on core 0, where the USB
  // interrupt is routed; producer k on core k; the consumer floats. One CPU:
  // everything on it. -1: any core.
  inline constexpr int core_usb = 0;
  inline constexpr int core_logger = 0;
  inline constexpr int core_consumer = -1;
  inline constexpr int
  core_producer (unsigned k)
  {
    return four ? static_cast<int> (k % ncpu) : -1;
  }
} // namespace capstone

#endif /* CAPSTONE_CORE_CONFIG_HPP_ */
