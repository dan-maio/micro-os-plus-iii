/*
 * capstone.cpp -- the application's flow: see capstone.hpp.
 *
 *   1. (four CPUs) cores 1-3 released;
 *   2. the card and its owner, the logger: every line from here on is logged;
 *   3. the USB device up (on the board), so the host can send its file while
 *      the rest runs;
 *   4. the churn: the pipeline's rounds, everything checked after each;
 *   5. the USB transfer waited for;
 *   6. the logger stopped, the log and the USB file read back from the card,
 *      the verdict.
 */

#include "capstone.hpp"
#include "churn/churn.hpp"
#include "core/config.hpp"
#include "core/threads.hpp"
#include "data/samples.hpp"
#include "storage/storage.hpp"
#include "usb/big_transfer.hpp"
#include "usb/usb_link.hpp"
#include "sdlog.hpp"
#include "tutor.hpp"

#if defined(OS_USE_SMP_SCHEDULER)
#include <smp.hpp>
#include <test-smp-boot.hpp>
#endif

using namespace os::rtos;
using tutor::check;
using tutor::sdlog::say;

namespace capstone
{
  void
  run (void)
  {
    (void)interrupts::uncritical_section::enter ();
    console ("Lesson 19, %s: the capstone -- threads, regions, a pool, queues, the SD card and the USB device.\n",
             four ? "four CPUs" : "one CPU");
    tutor::print_regions ();

#if defined(OS_USE_SMP_SCHEDULER)
    // ---- 1. Cores 1-3 (as in lesson 01).
    smp_install_boot_threads ();
    smp::start_secondary_cores ();
    const int joined_ms = test_wait_secondaries (3000);
    console ("  cores joined after %d ms: %s\n", joined_ms, test_join_summary ());
    check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
#endif

    // ---- 2. The card and its owner.
    console ("\n-- the card: %s\n", tutor::on_hardware ? "init, mount the FAT32 volume, tests/ ready"
                                                      : "none in this image (QEMU): the lines go to the UART only");
    if (!storage::start ())
      {
        check (false, "the SD card is ready");
        tutor::finish ("");
      }
    say ("  the logger owns the UART and the card (tests/%s); the USB file goes to tests/%s\n", log_leaf,
         usb_leaf);

    // ---- 3. The USB device.
    say ("\n-- the USB device: the DWC2 gadget behind the USB-C socket, %04x:%04x\n", USB_DWC2_VID, USB_DWC2_PID);
    const char* why = usb::start ();
    if (why == nullptr)
      say ("  up, its service thread on core %d; the host may send: usb_test_host --big <file>\n", core_usb);
    else
      say ("  not up: %s%s\n", why, tutor::on_hardware ? "" : " (QEMU has no device-mode DWC2)");
    if (tutor::on_hardware)
      check (why == nullptr, "the USB device is up");

    // Everything from here on must be given back: the USB file, the pool, every
    // round, the transfer. (The USB start keeps its event semaphore: before this
    // level.) The sync () brings the file system to a known level.
    tutor::sdlog::sync ();
    const std::size_t heap0 = tutor::heap_bytes ();
    if (why == nullptr)
      check (storage::open_file (), "tests/%s created and kept open for the transfer", usb_leaf);
    check (data::pool_create (), "the sample pool, on the heap: %u blocks", per_producer);

    // ---- 4. The churn.
    say ("\n-- the churn: %u rounds of %u producers (static, stack, new, pool) and one consumer\n", rounds, producers);
    const churn::summary ch = churn::run_all ();
    check (ch.matched == rounds, "every round's result was the reference's (%u of %u)", ch.matched, rounds);
    check (ch.misplaced == 0, "every sample lay where its source says");
    check (ch.clean == rounds, "after every round the heap was back and the pool empty");
    check (ch.threads == rounds * (producers + 1), "%u threads created and destroyed", ch.threads);
    if (four)
      check (ch.producer_cores == (1u << ncpu) - 1u, "the producers ran on all %u cores", ncpu);

    // ---- 5. The USB transfer.
    bool usb_done = false;
    if (usb::up ())
      {
        say ("\n-- the USB transfer: waiting for the host (at most %u s)\n", usb_wait_s);
        usb_done = usb::big::wait (usb_wait_s);
        const usb::big::result& u = usb::big::last ();
        if (usb_done)
          say ("  %lu B announced, %lu received, %lu echoed, in %lu ms; %u blocks to the card (waited %lu us at most); "
               "crc %08lx\n",
               static_cast<unsigned long> (u.announced), static_cast<unsigned long> (u.received),
               static_cast<unsigned long> (u.echoed), static_cast<unsigned long> (u.us / 1000), u.blocks,
               static_cast<unsigned long> (u.max_wait_us), static_cast<unsigned long> (u.crc));
        if (!usb_done)
          usb::diagnose ();
        check (usb_done, "the host's file arrived");
        check (usb_done && u.received == u.announced && u.echoed == u.received && u.stored,
               "every byte received, echoed and stored");
      }

    data::pool_destroy ();
    tutor::sdlog::sync (); // the file system back at its known level
    const std::size_t heap1_after_pool = tutor::heap_bytes ();

    // ---- 6. The read-back, the verdict.
    say ("\n-- the card read back\n");
    storage::stop (); // from here on, the console
    const storage::readback rb = storage::read_back ();
    const auto& st = tutor::sdlog::stats ();
    console ("  the churn: %u rounds, %u as the reference, %u clean, %u misplaced, %u threads\n", ch.rounds, ch.matched,
             ch.clean, ch.misplaced, ch.threads);
    if (storage::has_card ())
      {
        console ("  tests/%s: %lu B, %lu lines (%lu written); %s\n", log_leaf, static_cast<unsigned long> (rb.log_bytes),
                 static_cast<unsigned long> (rb.log_lines), static_cast<unsigned long> (st.lines.load ()),
                 rb.log_ok ? "as written" : "NOT as written");
        check (rb.log_ok, "the log read back: its size, CRC-32 and lines are those written");
      }
    if (usb_done)
      {
        const usb::big::result& u = usb::big::last ();
        console ("  USB: %lu B received, crc %08lx; tests/%s on the card: %lu B, crc %08lx\n",
                 static_cast<unsigned long> (u.received), static_cast<unsigned long> (u.crc), usb_leaf,
                 static_cast<unsigned long> (rb.file_bytes), static_cast<unsigned long> (rb.file_crc));
        check (rb.file_read && rb.file_bytes == u.received && rb.file_crc == u.crc,
               "the USB file read back from the card: its size and CRC-32 are those received");
      }

    console ("  heap: %u B before the pool and the rounds, %u B at the end\n", static_cast<unsigned> (heap0),
             static_cast<unsigned> (heap1_after_pool));
    check (heap1_after_pool == heap0, "the heap is back to its level");

    // What was verified: on the board everything; under QEMU (no card, no
    // device-mode USB) the churn.
    const char* const summary
        = !tutor::on_hardware ? (four ? "the capstone: rounds, regions, pool, queues; no SD card, no USB device "
                                        "under QEMU; four CPUs"
                                      : "the capstone: rounds, regions, pool, queues; no SD card, no USB device "
                                        "under QEMU; one CPU")
                              : (four ? "the capstone: rounds, regions, pool, queues, SD log and USB file verified; "
                                        "four CPUs"
                                      : "the capstone: rounds, regions, pool, queues, SD log and USB file verified; "
                                        "one CPU");
    tutor::finish (summary);
  }
} // namespace capstone
