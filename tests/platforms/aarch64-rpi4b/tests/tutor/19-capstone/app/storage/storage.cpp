/*
 * storage/storage.cpp -- see storage.hpp.
 */

#include "storage/storage.hpp"
#include "core/config.hpp"
#include "sdlog.hpp"
#include "tutor.hpp"

namespace capstone::storage
{
  bool
  start (void)
  {
    return tutor::sdlog::start (log_leaf, prio_logger, core_logger);
  }

  bool
  has_card (void)
  {
    return tutor::sdlog::has_card ();
  }

  namespace
  {
    alignas (64) std::uint8_t s_ring[ring_blocks][block_bytes]; // 512 KiB
    os::rtos::semaphore_counting s_free{ "ring", ring_blocks, ring_blocks };
    unsigned s_next = 0;
  } // namespace

  bool
  open_file (void)
  {
    return tutor::sdlog::stream_open (usb_leaf);
  }

  std::uint8_t*
  next_block (std::uint32_t& waited_us)
  {
    const std::uint32_t t0 = tutor::second_timer::now_us ();
    s_free.wait ();
    waited_us = tutor::second_timer::now_us () - t0;
    // The card's owner writes the blocks in the order handed over, so they
    // come free in that order too.
    std::uint8_t* b = s_ring[s_next];
    s_next = (s_next + 1) % ring_blocks;
    return b;
  }

  void
  submit_block (std::uint8_t* block, std::uint32_t len)
  {
    tutor::sdlog::stream_write_async (block, len, &s_free);
  }

  bool
  close_file (void)
  {
    // Every block back: every write done.
    for (unsigned k = 0; k < ring_blocks; ++k)
      s_free.wait ();
    for (unsigned k = 0; k < ring_blocks; ++k)
      s_free.post ();
    return tutor::sdlog::stream_close () && tutor::sdlog::stream_errors () == 0;
  }

  void
  stop (void)
  {
    tutor::sdlog::stop ();
  }

  readback
  read_back (void)
  {
    readback r{};
    r.log_ok = tutor::sdlog::verify (r.log_bytes, r.log_lines);
    r.file_read = tutor::sdlog::file_crc (usb_leaf, r.file_bytes, r.file_crc);
    return r;
  }

  std::uint32_t
  crc32 (std::uint32_t crc, const void* data, std::size_t len)
  {
    return tutor::sdlog::crc32 (crc, data, len);
  }
} // namespace capstone::storage
