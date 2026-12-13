/*
 * fs-test -- WeAct ESP32-C6-A: a FAT filesystem on the board's SPI flash.
 *
 * The 8 MB flash is split in two halves: the first for code (the original
 * firmware below 0x400000, the flash images' code part at 0x400000..
 * 0x4FFFFF), the second for data. The filesystem is ChaN's FatFs (R0.16,
 * ESP-IDF's copy, compiled unchanged) on 0x500000..0x7FFFFF, 3 MiB, 768
 * sectors of 4 KiB = the flash's erase sectors (diskio.cpp, the board's
 * flash.cpp; erases and writes below 0x500000 are refused).
 *
 * 1. Mount; format (FAT, no partition table) when there is no filesystem.
 * 2. Files kept by an earlier run: checked against their known content.
 * 3. Write FILE1.BIN..FILE5.BIN, 5 KiB each of pseudo-random content, then
 *    read each back: SHA-256 of what was written and of what was read must
 *    be equal.
 * 4. List the files and the free space.
 * 5. Ask on the log "delete all files? [y/n]", the answer read for 60 s
 *    from either serial port the log goes to: the C6's own USB (USB
 *    Serial/JTAG, the host's ttyACM) or UART0 RX (the "UART" connector):
 *    y deletes every file and lists again (empty); n, or no answer, keeps
 *    them for the next run. (The answer can also be preset in RAM,
 *    fs_test_answer, e.g. by OpenOCD after load_image.)
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <cmsis-plus/diag/trace.h>
#include <cmsis-plus/rtos/os.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include <esp32c6.hpp>
#include <flash.hpp>
#include <hw_result.hpp>
#include <uart.hpp>
#include <usb-serial.hpp>

#include "ff.h"

#include "fs-layout.h"
#include "sha256.hpp"

using namespace os;

static_assert (FS_BASE >= flash::WRITE_FLOOR,
               "the filesystem must lie above the code region");
static_assert (FS_BASE + FS_SIZE <= 0x800000u, "an 8 MB flash");

// Preset answer to the delete question ('y' or 'n'); 0: ask on the UART.
extern "C"
{
  volatile char fs_test_answer = 0;
}

namespace
{
  constexpr int file_count = 5;
  constexpr std::uint32_t file_size = 5u * 1024u;
  constexpr std::uint32_t answer_seconds = 60u;

  FATFS g_fs;
  FIL g_file;
  BYTE g_work[FF_MAX_SS]; // f_mkfs's work area
  std::uint8_t g_out[file_size];
  std::uint8_t g_in[file_size];

  void
  say (const char* fmt, ...) __attribute__ ((format (printf, 1, 2)));

  // A line on the UART log (and, under OpenOCD, the semihosting console).
  void
  say (const char* fmt, ...)
  {
    char line[160];
    va_list ap;
    va_start (ap, fmt);
    std::vsnprintf (line, sizeof (line), fmt, ap);
    va_end (ap);
    uart::write (line);
  }

  const char*
  hex (const std::uint8_t d[32], char out[65])
  {
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < 32; ++i)
      {
        out[2 * i] = digits[d[i] >> 4];
        out[2 * i + 1] = digits[d[i] & 0xF];
      }
    out[64] = '\0';
    return out;
  }

  // The content of FILEn.BIN: xorshift32 bytes, seeded by n.
  void
  make_content (int n, std::uint8_t* p)
  {
    std::uint32_t x = 0x9E3779B9u * static_cast<std::uint32_t> (n) + 1u;
    for (std::uint32_t i = 0; i < file_size; ++i)
      {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        p[i] = static_cast<std::uint8_t> (x >> 24);
      }
  }

  void
  file_name (int n, char out[16])
  {
    std::snprintf (out, 16, "FILE%d.BIN", n);
  }

  bool
  self_test_sha256 ()
  {
    // FIPS 180-2, appendix B.1: SHA-256("abc").
    static const std::uint8_t abc[32] = {
      0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea, 0x41, 0x41, 0x40,
      0xde, 0x5d, 0xae, 0x22, 0x23, 0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17,
      0x7a, 0x9c, 0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad
    };
    std::uint8_t d[32];
    sha256::hash ("abc", 3, d);
    return std::memcmp (d, abc, 32) == 0;
  }

  // Read a whole file into g_in; its size, or -1.
  long
  read_file (const char* name)
  {
    if (f_open (&g_file, name, FA_READ) != FR_OK)
      {
        return -1;
      }
    UINT got = 0;
    const FRESULT r = f_read (&g_file, g_in, sizeof (g_in), &got);
    f_close (&g_file);
    return r == FR_OK ? static_cast<long> (got) : -1;
  }

  // List the root folder; the number of files, -1 on error.
  int
  list_files (const char* title)
  {
    FF_DIR dir; // ESP-IDF's FatFs: DIR renamed FF_DIR
    FILINFO fi;
    if (f_opendir (&dir, "/") != FR_OK)
      {
        say ("fs-test: cannot open the root folder\n");
        return -1;
      }
    say ("fs-test: %s\n", title);
    int count = 0;
    std::uint32_t bytes = 0;
    while (f_readdir (&dir, &fi) == FR_OK && fi.fname[0] != '\0')
      {
        if ((fi.fattrib & AM_DIR) != 0)
          {
            say ("fs-test:   %-12s  <dir>\n", fi.fname);
            continue;
          }
        say ("fs-test:   %-12s %6lu bytes\n", fi.fname,
             static_cast<unsigned long> (fi.fsize));
        ++count;
        bytes += static_cast<std::uint32_t> (fi.fsize);
      }
    f_closedir (&dir);
    DWORD free_clusters = 0;
    FATFS* fs = nullptr;
    unsigned long free_kib = 0;
    if (f_getfree ("", &free_clusters, &fs) == FR_OK)
      {
        free_kib = static_cast<unsigned long> (free_clusters) * fs->csize
                   * (FS_SECTOR_SIZE / 1024u);
      }
    say ("fs-test:   %d file(s), %lu bytes; %lu KiB free of %lu KiB\n", count,
         static_cast<unsigned long> (bytes), free_kib,
         static_cast<unsigned long> (FS_SIZE / 1024u));
    return count;
  }

  // Files FILE1..5.BIN found at start (kept by an earlier run): their
  // content checked. Returns false on a mismatch.
  bool
  check_kept_files (int* kept)
  {
    bool ok = true;
    *kept = 0;
    for (int n = 1; n <= file_count; ++n)
      {
        char name[16];
        file_name (n, name);
        FILINFO fi;
        if (f_stat (name, &fi) != FR_OK)
          {
            continue;
          }
        ++*kept;
        const long got = read_file (name);
        make_content (n, g_out);
        std::uint8_t expected[32], found[32] = {};
        char hx[65];
        sha256::hash (g_out, file_size, expected);
        bool same = false;
        if (got == static_cast<long> (file_size))
          {
            sha256::hash (g_in, file_size, found);
            same = std::memcmp (expected, found, 32) == 0;
          }
        say ("fs-test:   kept from an earlier run: %s %ld bytes, sha256 %s "
             "%s\n",
             name, got, hex (found, hx), same ? "OK" : "MISMATCH");
        ok = ok && same;
      }
    return ok;
  }

  // The answer to the delete question: 'y', 'n', or 0 (no answer in time).
  // The question is a whole line (a terminal that shows lines only, or a
  // reader in canonical mode, would not show a line without its end); the
  // key is read from the C6's USB serial port and from UART0 RX.
  char
  ask_delete ()
  {
    using namespace esp32c6;
    const std::uint32_t dropped0 = usb_serial::dropped ();
    say ("fs-test: delete all files? press y or n (%u s; no answer: n)\n",
         static_cast<unsigned> (answer_seconds));
    const std::uint32_t dropped_q = usb_serial::dropped () - dropped0;
    // Drop what was typed before the question.
    while (uart::get_char () >= 0 || usb_serial::get_char () >= 0)
      {
      }
    const std::uint64_t t0 = systimer_now ();
    const std::uint64_t limit
        = static_cast<std::uint64_t> (SYSTIMER_HZ) * answer_seconds;
    char answer = 0;
    while (answer == 0 && systimer_now () - t0 < limit)
      {
        char c = fs_test_answer;
        if (c == 0)
          {
            int k = usb_serial::get_char ();
            if (k < 0)
              {
                k = uart::get_char ();
              }
            if (k >= 0)
              {
                c = static_cast<char> (k);
                if (c != 'y' && c != 'Y' && c != 'n' && c != 'N' && c != '\r'
                    && c != '\n')
                  {
                    say ("fs-test:   key 0x%02x ignored, press y or n\n", k);
                  }
              }
          }
        if (c == 'y' || c == 'Y')
          {
            answer = 'y';
          }
        else if (c == 'n' || c == 'N')
          {
            answer = 'n';
          }
        else
          {
            rtos::sysclock.sleep_for (10);
          }
      }
    // The USB console drops output the host does not collect within 1 ms.
    say ("fs-test:   USB serial: %lu byte(s) of the question dropped, %lu "
         "since start\n",
         static_cast<unsigned long> (dropped_q),
         static_cast<unsigned long> (usb_serial::dropped ()));
    if (answer != 0)
      {
        say ("fs-test: answer: %c\n", answer);
        return answer;
      }
    say ("fs-test: no answer within %u s\n",
         static_cast<unsigned> (answer_seconds));
    // What the UART connector's RX saw meanwhile.
    say ("fs-test:   UART0 RX: line %s, RX FIFO %lu, INT_RAW 0x%08lx\n",
         (read (UART_STATUS) & UART_STATUS_RXD) != 0u ? "idle (high)"
                                                     : "LOW",
         static_cast<unsigned long> (read (UART_STATUS) & 0xFFu),
         static_cast<unsigned long> (read (UART_INT_RAW)));
    return answer;
  }

  // Delete everything under `dir` ("" = the root): every file, kept from
  // any earlier session or not, and every folder, emptied first. The names
  // are read in batches (the folder is not changed while it is read), and
  // the batches repeat until the folder is empty.
  bool
  delete_tree (const char* dir, int depth, std::uint32_t* files,
               std::uint32_t* dirs)
  {
    if (depth > 8)
      {
        say ("fs-test:   folder tree too deep: %s\n", dir);
        return false;
      }
    for (;;)
      {
        struct entry
        {
          char name[13];
          bool is_dir;
        };
        entry batch[16];
        int n = 0;
        FF_DIR d; // ESP-IDF's FatFs: DIR renamed FF_DIR
        FILINFO fi;
        if (f_opendir (&d, dir[0] != '\0' ? dir : "/") != FR_OK)
          {
            say ("fs-test:   cannot open folder %s\n", dir);
            return false;
          }
        while (n < 16 && f_readdir (&d, &fi) == FR_OK && fi.fname[0] != '\0')
          {
            std::snprintf (batch[n].name, sizeof (batch[n].name), "%s",
                           fi.fname);
            batch[n].is_dir = (fi.fattrib & AM_DIR) != 0;
            ++n;
          }
        f_closedir (&d);
        if (n == 0)
          {
            return true; // empty
          }
        for (int i = 0; i < n; ++i)
          {
            char path[256]; // dir (< 256 by construction) + name
            std::snprintf (path, sizeof (path), "%s/%s", dir, batch[i].name);
            if (batch[i].is_dir
                && !delete_tree (path, depth + 1, files, dirs))
              {
                return false;
              }
            const FRESULT r = f_unlink (path);
            say ("fs-test:   delete %-20s %s\n", path,
                 r == FR_OK ? "done" : "FAILED");
            if (r != FR_OK)
              {
                return false;
              }
            ++*(batch[i].is_dir ? dirs : files);
          }
      }
  }

  bool
  delete_all ()
  {
    std::uint32_t files = 0;
    std::uint32_t dirs = 0;
    const bool ok = delete_tree ("", 0, &files, &dirs);
    say ("fs-test:   %lu file(s) and %lu folder(s) deleted\n",
         static_cast<unsigned long> (files),
         static_cast<unsigned long> (dirs));
    return ok;
  }

  // The flash driver alone, on the volume's last sector (FatFs formats it
  // afterwards anyway): erase -> all 0xFF; program a pattern across page
  // boundaries -> read back equal.
  bool
  flash_self_test ()
  {
    constexpr std::uint32_t off = FS_BASE + FS_SIZE - FS_SECTOR_SIZE;
    const std::uint64_t t0 = esp32c6::systimer_now ();
    const bool erased = flash::erase_sector (off);
    const unsigned long ms = static_cast<unsigned long> (
        (esp32c6::systimer_now () - t0) / (esp32c6::SYSTIMER_HZ / 1000u));
    say ("fs-test: flash self-test: erase 0x%06lx %s in %lu ms (step %d, "
         "status 0x%02x)\n",
         static_cast<unsigned long> (off), erased ? "done" : "FAILED", ms,
         flash::last_error (), flash::last_status ());
    if (!erased)
      {
        return false;
      }
    if (!flash::read_data (off, g_in, FS_SECTOR_SIZE))
      {
        say ("fs-test: flash self-test: read FAILED\n");
        return false;
      }
    std::uint32_t not_ff = 0;
    for (std::uint32_t i = 0; i < FS_SECTOR_SIZE; ++i)
      {
        not_ff += g_in[i] != 0xFF ? 1u : 0u;
      }
    say ("fs-test: flash self-test: after erase %lu byte(s) not 0xff\n",
         static_cast<unsigned long> (not_ff));
    for (std::uint32_t i = 0; i < 1000u; ++i)
      {
        g_out[i] = static_cast<std::uint8_t> (i * 7u + 3u);
      }
    // From offset 100: crosses the 256-byte page boundaries.
    const bool written = flash::write_data (off + 100u, g_out, 1000u);
    say ("fs-test: flash self-test: program 1000 bytes %s (step %d, status "
         "0x%02x)\n",
         written ? "done" : "FAILED", flash::last_error (),
         flash::last_status ());
    if (!written || !flash::read_data (off + 100u, g_in, 1000u))
      {
        return false;
      }
    const bool same = std::memcmp (g_out, g_in, 1000u) == 0;
    say ("fs-test: flash self-test: read back %s (first bytes %02x %02x "
         "%02x %02x)\n",
         same ? "equal" : "DIFFERENT", g_in[0], g_in[1], g_in[2], g_in[3]);
    return not_ff == 0 && same;
  }

  bool
  run ()
  {
    if (!self_test_sha256 ())
      {
        say ("fs-test: SHA-256 self-test FAILED\n");
        return false;
      }
    const std::uint32_t id = flash::jedec_id ();
    const char* maker = flash::maker (id);
    say ("fs-test: flash %s, JEDEC 0x%06lx, %lu MiB; status 0x%02x, read "
         "dummy +%u, SPI1 WAITI_CTRL 0x%08lx\n",
         maker != nullptr ? maker : "?", static_cast<unsigned long> (id),
         static_cast<unsigned long> (flash::size_bytes (id) >> 20),
         flash::status (), flash::read_dummy_extra (),
         static_cast<unsigned long> (
             esp32c6::read (esp32c6::SPI1_FLASH_WAITI_CTRL)));
    if (flash::size_bytes (id) < FS_BASE + FS_SIZE)
      {
        say ("fs-test: the flash is smaller than 8 MB\n");
        return false;
      }
    say ("fs-test: FatFs volume at 0x%06lx..0x%06lx (%lu KiB, %lu sectors of "
         "%lu bytes)\n",
         static_cast<unsigned long> (FS_BASE),
         static_cast<unsigned long> (FS_BASE + FS_SIZE - 1u),
         static_cast<unsigned long> (FS_SIZE / 1024u),
         static_cast<unsigned long> (FS_SECTORS),
         static_cast<unsigned long> (FS_SECTOR_SIZE));

    if (!flash_self_test ())
      {
        return false;
      }

    // 1. Mount, or format and mount.
    FRESULT r = f_mount (&g_fs, "", 1);
    if (r == FR_NO_FILESYSTEM)
      {
        say ("fs-test: no filesystem: formatting (FAT, no partition "
             "table)...\n");
        const std::uint64_t t0 = esp32c6::systimer_now ();
        const MKFS_PARM opt = { FM_FAT | FM_SFD, 1, 0, 0, 0 };
        r = f_mkfs ("", &opt, g_work, sizeof (g_work));
        say ("fs-test: f_mkfs() = %d in %lu ms\n", static_cast<int> (r),
             static_cast<unsigned long> ((esp32c6::systimer_now () - t0)
                                         / (esp32c6::SYSTIMER_HZ / 1000u)));
        if (r != FR_OK)
          {
            return false;
          }
        r = f_mount (&g_fs, "", 1);
      }
    if (r != FR_OK)
      {
        say ("fs-test: f_mount() = %d\n", static_cast<int> (r));
        return false;
      }
    say ("fs-test: mounted, FAT%s, cluster %lu bytes\n",
         g_fs.fs_type == FS_FAT12   ? "12"
         : g_fs.fs_type == FS_FAT16 ? "16"
                                    : "32",
         static_cast<unsigned long> (g_fs.csize * FS_SECTOR_SIZE));

    // 2. What an earlier run kept.
    bool ok = true;
    list_files ("files at start:");
    int kept = 0;
    ok = check_kept_files (&kept) && ok;

    // 3. Write, read back, compare hashes.
    say ("fs-test: writing %d files of %lu bytes, reading them back...\n",
         file_count, static_cast<unsigned long> (file_size));
    for (int n = 1; n <= file_count; ++n)
      {
        char name[16];
        file_name (n, name);
        make_content (n, g_out);
        std::uint8_t written[32], back[32];
        sha256::hash (g_out, file_size, written);

        const std::uint32_t s0 = g_sectors_written;
        const std::uint64_t t0 = esp32c6::systimer_now ();
        UINT put = 0;
        r = f_open (&g_file, name, FA_CREATE_ALWAYS | FA_WRITE);
        if (r == FR_OK)
          {
            r = f_write (&g_file, g_out, file_size, &put);
            const FRESULT c = f_close (&g_file);
            if (r == FR_OK)
              {
                r = c;
              }
          }
        const unsigned long ms = static_cast<unsigned long> (
            (esp32c6::systimer_now () - t0)
            / (esp32c6::SYSTIMER_HZ / 1000u));
        const long got = r == FR_OK ? read_file (name) : -1;
        if (got == static_cast<long> (file_size))
          {
            sha256::hash (g_in, file_size, back);
          }
        const bool same = r == FR_OK && put == file_size
                          && got == static_cast<long> (file_size)
                          && std::memcmp (written, back, 32) == 0;
        char hw[65];
        say ("fs-test:   %s written %u bytes (%lu ms, %lu sectors), read "
             "%ld: sha256 %s %s\n",
             name, static_cast<unsigned> (put), ms,
             static_cast<unsigned long> (g_sectors_written - s0), got,
             hex (written, hw), same ? "OK" : "MISMATCH");
        if (!same)
          {
            say ("fs-test:   (FatFs result %d)\n", static_cast<int> (r));
          }
        ok = ok && same;
      }

    // 4. List.
    const int listed = list_files ("files on the filesystem:");
    if (listed < file_count)
      {
        say ("fs-test: expected at least %d files\n", file_count);
        ok = false;
      }

    // 5. Delete or keep.
    const char answer = ask_delete ();
    if (answer == 'y')
      {
        ok = delete_all () && ok;
        const int left = list_files ("files after the deletion:");
        FF_DIR d;
        FILINFO fi;
        const bool empty = f_opendir (&d, "/") == FR_OK
                           && f_readdir (&d, &fi) == FR_OK
                           && fi.fname[0] == '\0';
        f_closedir (&d);
        if (left != 0 || !empty)
          {
            say ("fs-test: the filesystem is not empty after the "
                 "deletion\n");
            ok = false;
          }
      }
    else
      {
        say ("fs-test: files kept (they are checked at the next run)\n");
      }
    f_unmount ("");
    say ("fs-test: %lu flash sectors erased and written in this run\n",
         static_cast<unsigned long> (g_sectors_written));
    return ok;
  }
} // namespace

int
os_main (int argc, char* argv[])
{
  (void)argc;
  (void)argv;
  uart::write ("\nfs-test: FatFs on the SPI flash's second half\n");
  if (run ())
    {
      uart::write ("RESULT: PASS (fs-test)\n");
      hw_result::ok ();
    }
  else
    {
      uart::write ("RESULT: FAIL (fs-test)\n");
      hw_result::fail ();
    }
  return 0;
}
