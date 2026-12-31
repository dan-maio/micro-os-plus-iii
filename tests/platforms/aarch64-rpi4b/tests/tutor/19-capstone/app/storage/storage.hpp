/*
 * storage/storage.hpp -- the card, for the capstone: one owner (the course's SD
 * log, tutor/common/sdlog.*), which prints and logs every line and also
 * stores the USB file, and the read-back of both at the end.
 */

#ifndef CAPSTONE_STORAGE_STORAGE_HPP_
#define CAPSTONE_STORAGE_STORAGE_HPP_

#include <cstddef>
#include <cstdint>

namespace capstone::storage
{
  // The card and its owner; false when the card fails (on the board).
  bool
  start (void);

  // The card is in use (the board).
  bool
  has_card (void);

  // ---- The USB file: a ring of buffers between the USB thread and the card.
  //
  // The USB thread fills a block and hands it over without waiting; the card's
  // owner writes the blocks, in order, into the file it keeps open, and frees
  // each one when written. The USB thread waits only when every block is
  // still waiting for the card -- and then for one block's write. (Waiting for
  // the card on every block, 32 KiB at a time, kept it away from the bus
  // longer than the host tolerates: more than 20 ms, less than 50.)
  inline constexpr unsigned ring_blocks = 16;
  inline constexpr std::uint32_t block_bytes = 32 * 1024;

  // The file created and kept open, before any transfer (creating it takes
  // time the bus does not have).
  bool
  open_file (void);

  // The next free block (waits while there is none); `waited_us`: how long.
  std::uint8_t*
  next_block (std::uint32_t& waited_us);

  // A filled block to the card's owner; returns at once.
  void
  submit_block (std::uint8_t* block, std::uint32_t len);

  // Every block written, the file closed. True when no write failed.
  bool
  close_file (void);

  // The owner writes out what it holds and returns; from here on the console.
  void
  stop (void);

  struct readback
  {
    bool log_ok;          // the log: size, CRC-32, newlines as written
    std::uint32_t log_bytes;
    std::uint32_t log_lines;
    bool file_read;       // the USB file could be read back
    std::uint32_t file_bytes;
    std::uint32_t file_crc;
  };

  // After stop ().
  readback
  read_back (void);

  // CRC-32 (zlib's), continued from `crc` (0 to start).
  std::uint32_t
  crc32 (std::uint32_t crc, const void* data, std::size_t len);
} // namespace capstone::storage

#endif /* CAPSTONE_STORAGE_STORAGE_HPP_ */
