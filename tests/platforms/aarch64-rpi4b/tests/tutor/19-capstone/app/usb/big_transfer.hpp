/*
 * usb/big_transfer.hpp -- the file transfer over USB, as the host tool
 * `usb_test_host --big <file>` (luckfox-lyra/smp_test6/host/) speaks it:
 *
 *   host -> device  one 512-byte packet: 0x02, the length (32 bits, big-endian)
 *   host -> device  the file, streamed
 *   device -> host  every byte echoed back as it arrives (the host saves the
 *                   echo as <file>.bak and compares)
 *   device -> host  0x02, the count (32 bits, big-endian), 'O', 'K'
 *
 * Here the device also stores the file on the card, through its owner
 * (storage/storage.hpp): the bytes are received straight into the blocks of
 * a ring, each full block handed to the card's owner without waiting; and
 * keeps its CRC-32.
 */

#ifndef CAPSTONE_USB_BIG_TRANSFER_HPP_
#define CAPSTONE_USB_BIG_TRANSFER_HPP_

#include <cstdint>

namespace capstone::usb::big
{
  struct result
  {
    bool done;
    std::uint32_t announced; // the length in the header
    std::uint32_t received;
    std::uint32_t echoed;
    std::uint32_t crc;       // of the bytes received
    unsigned blocks;         // written to the card
    bool stored;             // every block written
    std::uint32_t us;        // from the header to the ack
    std::uint32_t max_wait_us; // the longest wait for a free block of the ring
    unsigned bad_headers;
  };

  // The USB service thread's work once the host has configured the device
  // (usb_dwc2::set_configured_callback): serves transfers, one after another.
  void
  serve (void* arg);

  // Wait, at most `seconds`, for the first transfer to end.
  bool
  wait (unsigned seconds);

  const result&
  last (void);
} // namespace capstone::usb::big

#endif /* CAPSTONE_USB_BIG_TRANSFER_HPP_ */
