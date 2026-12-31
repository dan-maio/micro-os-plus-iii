/*
 * sdlog.cpp -- the SD log of the µOS++ tutorial: see sdlog.hpp.
 */

#if defined(TUTOR_SD_LOG)

#include "sdlog.hpp"
#include "tutor.hpp"

#include <uart.hpp>

// The card is used only by the `hwd` images (the board).
#if defined(HW_BUILD) && !defined(TUTOR_SD_CARD)
#define TUTOR_SD_CARD
#endif

#if defined(TUTOR_SD_CARD)
#include <cmsis-plus/posix-io/file-system.h>
#include <cmsis-plus/posix-io/io.h>
#include <uos-test-storage.h>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <cstdarg>
#include <cstdio>
#include <cstring>

using namespace os::rtos;

extern "C" unsigned port_cpu_id (void);

namespace tutor
{
  namespace sdlog
  {
    enum class op : std::uint8_t
    {
      line,
      sync,
      stop,
      file,
      stream_open,
      stream_write,
      stream_close,
      stream_write_async
    };

    struct message
    {
      op what = op::line;
      std::uint8_t len = 0;
      bool append = false;   // op::file
      const char* leaf = nullptr; // op::file
      const void* data = nullptr;
      std::uint32_t data_len = 0;
      semaphore* done = nullptr; // op::stream_write_async
      char text[line_max];
    };

    static message_queue_inclusive<message, queue_slots> s_queue{ "log" };
    static semaphore_binary s_ack{ "log_ack", 0 };
    static thread* s_logger = nullptr;
    static const char* s_leaf = nullptr;
    static bool s_card = false;
    static std::uint32_t s_card_ms = 0;
    static std::size_t s_card_heap = 0;
    static observer_t volatile s_observer = nullptr;
    static counters s_counters;
    static bool s_file_ok = false; // the last op::file's (or op::stream_*'s) result
#if defined(TUTOR_SD_CARD)
    static os::posix::io* s_stream = nullptr;
#endif
    static std::atomic<std::uint32_t> s_stream_errors{ 0 };

    static char s_buf[buffer_bytes];
    static std::size_t s_len = 0;
    static std::uint32_t s_crc = 0; // CRC-32 (IEEE) of what is on the card

#if defined(TUTOR_SD_CARD)
    // ---- The files, through µOS++ POSIX I/O: tests/<leaf> on the card's FAT
    // volume, mounted at /sd/ (board-tests/portable-test-storage.cpp).

    static os::posix::io*
    open_file (const char* leaf, int flags)
    {
      char path[64];
      std::snprintf (path, sizeof (path), "/sd/tests/%s", leaf);
      return os::posix::open (path, flags, 0666);
    }

    static bool
    write_all (os::posix::io* f, const void* data, std::uint32_t len)
    {
      return f != nullptr && f->write (data, len) == static_cast<ssize_t> (len);
    }

    // The whole of `data` at the end of the file, or as its new content.
    static bool
    put_file (const char* leaf, const void* data, std::uint32_t len, bool append)
    {
      os::posix::io* f = open_file (leaf, O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC));
      if (f == nullptr)
        return false;
      const bool ok = write_all (f, data, len);
      return f->close () == 0 && ok;
    }

    // The file system keeps closed file objects to use again: an open () takes
    // one of them and deletes the others, or makes one when there is none. So,
    // with no other file open, one open () and close () of the log leave exactly
    // one, whatever came before, and the heap can be compared.
    static bool
    settle_files (int flags)
    {
      os::posix::io* f = open_file (s_leaf, flags);
      return f != nullptr && f->close () == 0;
    }

    static bool
    file_size (const char* leaf, std::uint32_t& size)
    {
      char path[64];
      std::snprintf (path, sizeof (path), "/sd/tests/%s", leaf);
      struct stat st;
      if (os::posix::stat (path, &st) != 0)
        return false;
      size = static_cast<std::uint32_t> (st.st_size);
      return true;
    }
#endif

    std::uint32_t
    crc32 (std::uint32_t crc, const void* data, std::size_t len)
    {
      crc = ~crc;
      const auto* p = static_cast<const std::uint8_t*> (data);
      for (std::size_t i = 0; i < len; ++i)
        {
          crc ^= p[i];
          for (int k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
      return ~crc;
    }

    // The buffer appended to the file, then emptied. Without a card it is
    // only emptied.
    static void
    flush (std::atomic<std::uint32_t>& reason)
    {
      if (s_len == 0)
        return;
      reason.fetch_add (1);
#if defined(TUTOR_SD_CARD)
      if (s_card)
        {
          const std::uint32_t t0 = second_timer::now_us ();
          if (put_file (s_leaf, s_buf, static_cast<std::uint32_t> (s_len), true))
            {
              s_counters.written.fetch_add (static_cast<std::uint32_t> (s_len));
              s_crc = crc32 (s_crc, s_buf, s_len);
            }
          else
            s_counters.write_errors.fetch_add (1);
          const std::uint32_t us = second_timer::now_us () - t0;
          if (us > s_counters.max_flush_us.load ())
            s_counters.max_flush_us.store (us);
        }
#endif
      s_len = 0;
    }

    static void*
    logger_body (void*)
    {
      for (;;)
        {
          message m;
          // Half a second without a line writes out what is buffered.
          if (s_queue.timed_receive (&m, idle_ms) != result::ok)
            {
              flush (s_counters.flushes_idle);
              continue;
            }
          s_counters.cpus.fetch_or (1u << port_cpu_id ());
          if (m.what == op::line)
            {
              m.text[m.len] = '\0';
              if (s_observer != nullptr)
                s_observer (m.text, m.len);
#if defined(HW_BUILD)
              uart::uart1.puts_uart (m.text); // not one semihosting call per line
#else
              uart::uart1.puts (m.text); // QEMU: mirrored, at no cost
#endif
              if (s_len + m.len > sizeof (s_buf))
                flush (s_counters.flushes_full);
              std::memcpy (s_buf + s_len, m.text, m.len);
              s_len += m.len;
              s_counters.messages.fetch_add (1);
              std::uint32_t nl = 0;
              for (std::size_t i = 0; i < m.len; ++i)
                nl += m.text[i] == '\n';
              s_counters.lines.fetch_add (nl);
              s_counters.bytes.fetch_add (m.len);
            }
          else if (m.what == op::file)
            {
              s_file_ok = true;
#if defined(TUTOR_SD_CARD)
              if (s_card)
                s_file_ok = put_file (m.leaf, m.data, m.data_len, m.append);
#endif
              s_ack.post ();
            }
          else if (m.what == op::stream_write_async)
            {
              bool ok = true;
#if defined(TUTOR_SD_CARD)
              if (s_card)
                ok = write_all (s_stream, m.data, m.data_len);
#endif
              if (!ok)
                s_stream_errors.fetch_add (1);
              m.done->post ();
            }
          else if (m.what == op::stream_open || m.what == op::stream_write || m.what == op::stream_close)
            {
              s_file_ok = true;
#if defined(TUTOR_SD_CARD)
              if (s_card)
                {
                  if (m.what == op::stream_open)
                    {
                      s_stream = open_file (m.leaf, O_WRONLY | O_CREAT | O_TRUNC);
                      s_file_ok = s_stream != nullptr;
                    }
                  else if (m.what == op::stream_write)
                    s_file_ok = write_all (s_stream, m.data, m.data_len);
                  else
                    {
                      s_file_ok = s_stream != nullptr && s_stream->close () == 0;
                      s_stream = nullptr;
                    }
                }
#endif
              s_ack.post ();
            }
          else
            {
              flush (s_counters.flushes_sync);
#if defined(TUTOR_SD_CARD)
              if (s_card)
                settle_files (O_RDONLY);
#endif
              s_ack.post ();
              if (m.what == op::stop)
                return nullptr;
            }
        }
    }

    // check ()'s lines, while the logger runs.
    static void
    output (const char* text)
    {
      say ("%s", text);
    }

    bool
    start (const char* leaf, thread::priority_t prio, int core)
    {
      s_leaf = leaf;
      s_card = false;
      s_len = 0;
      s_crc = 0;
#if defined(TUTOR_SD_CARD)
      const std::uint32_t t0 = second_timer::now_us ();
      const std::size_t heap0 = heap_bytes ();
      // Opens the card and mounts its FAT volume at /sd/ (never formatted),
      // makes /sd/tests/; prints the reason when it cannot.
      uos_test_storage_start ();
      struct stat st;
      if (os::posix::stat ("/sd/tests", &st) != 0)
        {
          console ("  no FAT volume at /sd/\n");
          return false;
        }
      char path[64];
      std::snprintf (path, sizeof (path), "/sd/tests/%s", leaf);
      os::posix::unlink (path); // the old one, if any
      if (!settle_files (O_WRONLY | O_CREAT | O_TRUNC))
        {
          console ("  cannot create /sd/tests/%s\n", leaf);
          return false;
        }
      s_card_heap = heap_bytes () - heap0;
      s_card_ms = (second_timer::now_us () - t0 + 500) / 1000;
      s_card = true;
#endif

      thread::attributes attr = thread::initializer;
      attr.th_stack_size_bytes = 8 * 1024;
      attr.th_priority = prio;
#if defined(OS_USE_SMP_SCHEDULER)
      if (core >= 0)
        attr.th_cpu_affinity = 1u << core;
#else
      (void)core;
#endif
      s_logger = new thread ("logger", logger_body, nullptr, attr);
      set_output (output);
      return true;
    }

    bool
    has_card (void)
    {
      return s_card;
    }

    std::uint32_t
    card_start_ms (void)
    {
      return s_card_ms;
    }

    std::size_t
    card_heap_bytes (void)
    {
      return s_card_heap;
    }

    bool
    say (const char* fmt, ...)
    {
      message m;
      std::va_list args;
      va_start (args, fmt);
      int n = std::vsnprintf (m.text, sizeof (m.text), fmt, args);
      va_end (args);
      if (n < 0)
        n = 0;
      if (n > static_cast<int> (sizeof (m.text)) - 1)
        n = static_cast<int> (sizeof (m.text)) - 1;
      m.len = static_cast<std::uint8_t> (n);
      if (s_queue.try_send (&m) == result::ok)
        return false;
      s_queue.send (&m); // the queue is full: wait for a slot
      return true;
    }

    static void
    request (op what)
    {
      message m;
      m.what = what;
      s_queue.send (&m);
      s_ack.wait ();
    }

    void
    sync (void)
    {
      request (op::sync);
    }

    static bool
    stream_request (op what, const char* leaf, const void* data, std::uint32_t len)
    {
      message m;
      m.what = what;
      m.leaf = leaf;
      m.data = data;
      m.data_len = len;
      s_queue.send (&m);
      s_ack.wait ();
      return s_file_ok;
    }

    bool
    stream_open (const char* leaf)
    {
      return stream_request (op::stream_open, leaf, nullptr, 0);
    }

    bool
    stream_write (const void* data, std::uint32_t len)
    {
      return stream_request (op::stream_write, nullptr, data, len);
    }

    bool
    stream_close (void)
    {
      return stream_request (op::stream_close, nullptr, nullptr, 0);
    }

    void
    stream_write_async (const void* data, std::uint32_t len, semaphore* done)
    {
      message m;
      m.what = op::stream_write_async;
      m.data = data;
      m.data_len = len;
      m.done = done;
      s_queue.send (&m);
    }

    std::uint32_t
    stream_errors (void)
    {
      return s_stream_errors.load ();
    }

    bool
    write_file (const char* leaf, const void* data, std::uint32_t len, bool append)
    {
      message m;
      m.what = op::file;
      m.leaf = leaf;
      m.data = data;
      m.data_len = len;
      m.append = append;
      s_queue.send (&m);
      s_ack.wait ();
      return s_file_ok;
    }

    void
    stop (void)
    {
      set_output (nullptr);
      request (op::stop);
      s_logger->join ();
      delete s_logger;
      s_logger = nullptr;
    }

    bool
    verify (std::uint32_t& on_card, std::uint32_t& lines_on_card)
    {
      on_card = 0;
      lines_on_card = 0;
#if defined(TUTOR_SD_CARD)
      if (!s_card)
        return true;
      const std::uint32_t want = s_counters.written.load ();
      if (!file_size (s_leaf, on_card))
        return false;
      bool ok = s_counters.write_errors.load () == 0 && on_card == want && want == s_counters.bytes.load ();
      if (on_card == 0 || on_card != want)
        return false;
      auto* buf = new char[on_card];
      os::posix::io* f = open_file (s_leaf, O_RDONLY);
      const bool loaded = f != nullptr && f->read (buf, on_card) == static_cast<ssize_t> (on_card);
      if (f != nullptr)
        f->close ();
      if (!loaded)
        ok = false;
      else
        {
          for (std::uint32_t i = 0; i < on_card; ++i)
            if (buf[i] == '\n')
              ++lines_on_card;
          ok = ok && crc32 (0, buf, on_card) == s_crc && lines_on_card == s_counters.lines.load ();
        }
      delete[] buf;
      return ok;
#else
      return true;
#endif
    }

    bool
    file_crc (const char* leaf, std::uint32_t& size, std::uint32_t& crc)
    {
      size = 0;
      crc = 0;
#if defined(TUTOR_SD_CARD)
      if (!s_card || !file_size (leaf, size))
        return false;
      os::posix::io* f = open_file (leaf, O_RDONLY);
      if (f == nullptr)
        return false;
      bool ok = true;
      for (std::uint32_t off = 0; ok && off < size;)
        {
          const std::uint32_t n = size - off < sizeof (s_buf) ? size - off : sizeof (s_buf);
          ok = f->read (s_buf, n) == static_cast<ssize_t> (n);
          if (ok)
            crc = crc32 (crc, s_buf, n);
          off += n;
        }
      return f->close () == 0 && ok;
#else
      (void)leaf;
      return false;
#endif
    }

    const counters&
    stats (void)
    {
      return s_counters;
    }

    thread*
    logger (void)
    {
      return s_logger;
    }

    void
    set_observer (observer_t observer)
    {
      s_observer = observer;
    }
  } // namespace sdlog
} // namespace tutor

#endif // TUTOR_SD_LOG
