/*
 * sdlog.hpp -- the SD log of the µOS++ tutorial (tutor/README.md, from
 * lesson 16).
 *
 * One logger thread owns the UART and the SD card. Every other thread sends
 * it lines through a message queue (`say()`); the logger prints each line on
 * the UART -- only there: not mirrored to semihosting, whose call per line
 * through the probe costs more than the card -- and gathers it in a 4 KiB
 * buffer, which it appends to tests/<leaf> on the card's existing FAT32
 * volume (never formatted) when the buffer is full, after half a second
 * without a line, and on `sync()`.
 * At the end `verify()` reads the file back and compares its size, its CRC-32
 * and its line count with what was written.
 *
 * The card exists only in the `hwd` images (the board): under QEMU the lines
 * go to the UART only, everything else is the same.
 *
 * Compiled only into the lessons that define TUTOR_SD_LOG
 * (this platform's tests/tests.cmake), which also use the card through µOS++
 * POSIX I/O (UOS_TESTS_STORAGE, board-tests/portable-test-storage.cpp).
 */

#ifndef UOS_TUTOR_SDLOG_HPP_
#define UOS_TUTOR_SDLOG_HPP_

#include <cmsis-plus/rtos/os.h>

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace tutor
{
  namespace sdlog
  {
    inline constexpr std::size_t line_max = 110; // a longer line is cut
    inline constexpr std::size_t queue_slots = 64;
    inline constexpr std::size_t buffer_bytes = 4096;
    inline constexpr unsigned idle_ms = 500;

    // What the logger did, updated by the logger thread as it goes.
    struct counters
    {
      std::atomic<std::uint32_t> messages{ 0 };      // lines taken from the queue (one say () each)
      std::atomic<std::uint32_t> lines{ 0 };         // their newlines
      std::atomic<std::uint32_t> bytes{ 0 };         // their bytes
      std::atomic<std::uint32_t> written{ 0 };       // bytes appended to the card
      std::atomic<std::uint32_t> flushes_full{ 0 };  // the buffer was full
      std::atomic<std::uint32_t> flushes_idle{ 0 };  // no line for idle_ms
      std::atomic<std::uint32_t> flushes_sync{ 0 };  // sync () or stop ()
      std::atomic<std::uint32_t> write_errors{ 0 };
      std::atomic<std::uint32_t> max_flush_us{ 0 };  // the longest append
      std::atomic<std::uint32_t> cpus{ 0 };          // the cores it ran on (a mask)
    };

    // Bring the card up (on the board: init, mount, /tests, remove the old
    // tests/<leaf>), then create the logger at `prio`, on core `core` (with
    // more than one CPU; -1: any). False, with the reason printed, when the
    // card fails.
    bool
    start (const char* leaf, os::rtos::thread::priority_t prio, int core);

    // The card is in use (the board), not just the UART (QEMU).
    bool
    has_card (void);

    // How long the card's start took, in milliseconds.
    std::uint32_t
    card_start_ms (void);

    // The heap the card's start took for good: the mounted volume's, and the one
    // closed file object the file system keeps to use again (as after every
    // sync (), when no stream is open). Zero without a card.
    std::size_t
    card_heap_bytes (void);

    // Queue one line for the logger; waits while the queue is full. True when
    // it had to wait.
    bool
    say (const char* fmt, ...) __attribute__ ((format (printf, 1, 2)));

    // Have the logger append what it holds to the card, and wait until it has.
    void
    sync (void);

    // Write `len` bytes to tests/<leaf> through the logger, the card's owner
    // (from lesson 19: the USB thread stores a file this way): the start of
    // the file when `append` is false, else at its end. Waits for the
    // logger's answer; true when written. Without a card: true, nothing
    // written.
    bool
    write_file (const char* leaf, const void* data, std::uint32_t len, bool append);

    // A file written in pieces and kept open between them (from lesson 19:
    // the USB file, as it arrives). Each piece is then only its data sectors
    // (and a FAT entry per cluster); the directory entry is written once, at
    // the close. One such file at a time; each call waits for the logger.
    bool
    stream_open (const char* leaf);
    bool
    stream_write (const void* data, std::uint32_t len);
    bool
    stream_close (void);

    // A piece written without waiting: the logger writes it in its turn, then
    // posts `done` (from lesson 19: the USB thread hands over a full buffer
    // and goes back to the bus). The caller must not touch `data` before
    // `done` is posted. Failed writes are counted (stream_errors ()).
    void
    stream_write_async (const void* data, std::uint32_t len, os::rtos::semaphore* done);

    std::uint32_t
    stream_errors (void);

    // sync (), then the logger returns; it is joined and deleted.
    void
    stop (void);

    // After stop (): the file read back; its size in `on_card`, its newlines
    // in `lines_on_card`. True when the size, the CRC-32 and the newlines are
    // those written and no append failed. Without a card, true and zeros.
    bool
    verify (std::uint32_t& on_card, std::uint32_t& lines_on_card);

    // After stop (): tests/<leaf> read back from the card, 4 KiB at a time:
    // its size and CRC-32. False when it cannot be read (or without a card).
    bool
    file_crc (const char* leaf, std::uint32_t& size, std::uint32_t& crc);

    // CRC-32 (IEEE 802.3, as zlib's), continued from `crc` (0 to start).
    std::uint32_t
    crc32 (std::uint32_t crc, const void* data, std::size_t len);

    const counters&
    stats (void);

    os::rtos::thread*
    logger (void);

    // Called by the logger with every line, before it prints it.
    using observer_t = void (*) (const char* text, std::size_t len);

    void
    set_observer (observer_t observer);
  } // namespace sdlog
} // namespace tutor

#endif /* UOS_TUTOR_SDLOG_HPP_ */
