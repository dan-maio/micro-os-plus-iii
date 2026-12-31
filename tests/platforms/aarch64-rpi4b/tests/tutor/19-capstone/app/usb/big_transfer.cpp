/*
 * usb/big_transfer.cpp -- see big_transfer.hpp.
 */

#include "usb/big_transfer.hpp"
#include "storage/storage.hpp"
#include "tutor.hpp"

#include <usb_dwc2.hpp>


using namespace os::rtos;

namespace capstone::usb::big
{
  namespace
  {
    constexpr std::uint8_t cmd_big = 0x02;

    // DMA buffers: cache-line aligned, sizes multiples of the 512-byte packet.
    // The file's bytes go straight into the storage ring's blocks.
    alignas (64) std::uint8_t s_header[512];
    alignas (64) std::uint8_t s_ack[64];
    constexpr std::uint32_t chunk = 16 * 1024; // one ep_read (), one echo

    semaphore_binary s_done{ "usb_done", 0 };
    result s_last{};

    std::uint32_t
    be32 (const std::uint8_t* p)
    {
      return (std::uint32_t{ p[0] } << 24) | (std::uint32_t{ p[1] } << 16) | (std::uint32_t{ p[2] } << 8) | p[3];
    }

    void
    transfer (std::uint32_t len)
    {
      result r{};
      r.announced = len;
      const std::uint32_t t0 = tutor::second_timer::now_us ();
      std::uint32_t waited = 0;
      std::uint8_t* block = storage::next_block (waited);
      std::uint32_t used = 0;

      while (r.received < len)
        {
          const std::uint32_t left = len - r.received;
          const std::uint32_t want = left < chunk ? left : chunk;
          const int n = usb_dwc2::ep_read (block + used, want); // DMA into the block
          if (n <= 0)
            break;
          const auto got = static_cast<std::uint32_t> (n);
          if (usb_dwc2::ep_write_stream (block + used, got) == n) // the echo, at once: one long stream
            r.echoed += got;
          r.crc = storage::crc32 (r.crc, block + used, got);
          r.received += got;
          used += got;
          // A full block to the card's owner, and on with the next one: the
          // bus is not left waiting for the card.
          if (used == storage::block_bytes || (got < want && used != 0))
            {
              storage::submit_block (block, used);
              ++r.blocks;
              block = storage::next_block (waited);
              if (waited > r.max_wait_us)
                r.max_wait_us = waited;
              used = 0;
            }
        }
      if (used != 0)
        {
          storage::submit_block (block, used);
          ++r.blocks;
        }
      else
        storage::submit_block (block, 0); // the block taken last, given back unused

      s_ack[0] = cmd_big;
      s_ack[1] = static_cast<std::uint8_t> (r.received >> 24);
      s_ack[2] = static_cast<std::uint8_t> (r.received >> 16);
      s_ack[3] = static_cast<std::uint8_t> (r.received >> 8);
      s_ack[4] = static_cast<std::uint8_t> (r.received);
      s_ack[5] = 'O';
      s_ack[6] = 'K';
      usb_dwc2::ep_write (s_ack, 7);
      r.us = tutor::second_timer::now_us () - t0;
      // The host has everything; now the last blocks to the card, the close.
      r.stored = storage::close_file ();
      r.done = true;
      r.bad_headers = s_last.bad_headers;
      s_last = r;
      s_done.post ();
    }
  } // namespace

  void
  serve (void*)
  {
    for (;;)
      {
        const int n = usb_dwc2::ep_read (s_header, sizeof (s_header));
        if (n >= 5 && s_header[0] == cmd_big)
          transfer (be32 (s_header + 1));
        else
          ++s_last.bad_headers;
      }
  }

  bool
  wait (unsigned seconds)
  {
    return s_done.timed_wait (seconds * 1000u) == os::rtos::result::ok;
  }

  const result&
  last (void)
  {
    return s_last;
  }
} // namespace capstone::usb::big
