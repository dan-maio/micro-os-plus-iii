/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2018-2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/posix-io/device.h>
#include <cmsis-plus/posix/sys/ioctl.h>

#include <cmsis-plus/rtos/os.h>
#include <cmsis-plus/diag/instrumentation.h>

#include <cstring>
#include <cassert>
#include <cerrno>
#include <cstdarg>
#include <unistd.h>

// ----------------------------------------------------------------------------

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wc++98-compat"
#if (__clang_major__ >= 20)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
#endif // (__clang_major__ >= 20)
#endif

// ----------------------------------------------------------------------------

namespace os
{
  namespace posix
  {
    // ========================================================================

    device::device (device_impl& impl, type t, const char* name)
        : io{ impl, t }, //
          name_ (name)
    {
      instrumentation::posix::device::create (this,
                                              static_cast<unsigned int> (t));

#if defined(OS_TRACE_POSIX_IO_DEVICE)
      trace::printf ("device::%s(\"%s\")=%p\n", __func__, name_, this);
#endif
    }

    device::~device ()
    {
      instrumentation::posix::device::destroy (this);

#if defined(OS_TRACE_POSIX_IO_DEVICE)
      trace::printf ("device::%s() @%p\n", __func__, this);
#endif

      registry_links_.unlink ();

      name_ = nullptr;
    }

    // ------------------------------------------------------------------------

    int
    device::open (const char* path, int oflag, ...)
    {
      // Forward to the variadic version of the function.
      std::va_list args;
      va_start (args, oflag);
      int ret = vopen (path, oflag, args);
      va_end (args);

      return ret;
    }

    /**
     * @details
     * At the first `open()`, the implementation opens the device with
     * `do_vopen()`, and a file descriptor is allocated. While the device
     * is open, the next calls do not reach the implementation; they only
     * count the opens, and return the same file descriptor. The flags of
     * these calls are ignored.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`open()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/open.html).
     *  <br>Differences from the standard:
     *  - POSIX requires a new file descriptor, with its own open file
     * description (the flags and the offset), at each `open()`. A future
     * minor version will do so; programs must not rely on receiving the
     * same file descriptor, and must close each file descriptor returned
     * by `open()` with its own `close()`, even when it has the same value
     * as another one;
     *  - a file descriptor must not be used after it was closed, even if
     * another `open()` of the same device keeps it valid at present.
     */
    int
    device::vopen (const char* path, int oflag, std::va_list args)
    {
      instrumentation::posix::device::vopen (this, path, oflag);

#if defined(OS_TRACE_POSIX_IO_DEVICE)
      trace::printf ("device::%s(\"%s\") @%p\n", __func__, path ? path : "",
                     this);
#endif

      int ret = 0;
      if (impl ().open_count_ == 0)
        {
          // If so, use the implementation to open the device.
          ret = impl ().do_vopen (path, oflag, args);
          if (ret < 0)
            {
              // Open failed.
              instrumentation::posix::device::vopen_retval (this, -1);
              return -1;
            }

          auto iop = alloc_file_descriptor ();
          if (iop == nullptr)
            {
              instrumentation::posix::device::vopen_retval (this, -1);
              return -1;
            }
        }
      ++(impl ().open_count_);
      ret = file_descriptor ();
#if defined(OS_TRACE_POSIX_IO_DEVICE)
      trace::printf ("device::%s(\"%s\")=%p fd=%d\n", __func__,
                     path ? path : "", this, ret);
#endif

      instrumentation::posix::device::vopen_retval (this, ret);
      return ret;
    }

    /**
     * @details
     * Each successful `open()` must be matched by a `close()`. Only the
     * last one closes the device, with `do_close()`, and frees the file
     * descriptor; until then, the file descriptor remains valid, but it
     * must not be used by the code which closed it, since a future
     * version will give each `open()` its own file descriptor.
     */
    int
    device::close (void)
    {
      instrumentation::posix::device::close (this);

#if defined(OS_TRACE_POSIX_IO_DEVICE)
      trace::printf ("device::%s() @%p\n", __func__, this);
#endif

      int ret = 0;
      if (impl ().open_count_ == 1)
        {
          ret = io::close ();
        }

      if (impl ().open_count_ > 0)
        {
          // Must be after close(), to keep do_is_open() true.
          --(impl ().open_count_);
        }

      instrumentation::posix::device::close_retval (this, ret);
      return ret;
    }

    int
    device::ioctl (int request, ...)
    {
      // Forward to the variadic version of the function.
      std::va_list args;
      va_start (args, request);
      int ret = vioctl (request, args);
      va_end (args);

      return ret;
    }

#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wsuggest-final-methods"
#endif
    int
    device::vioctl (int request, std::va_list args)
    {
      instrumentation::posix::device::vioctl (this, request);

#if defined(OS_TRACE_POSIX_IO_DEVICE)
      trace::printf ("device::%s(%d) @%p\n", __func__, request, this);
#endif

      if (impl ().open_count_ == 0)
        {
          errno = EBADF; // Not opened.
          instrumentation::posix::device::vioctl_retval (this, -1);

          return -1;
        }

      int ret = impl ().do_vioctl (request, args);

      instrumentation::posix::device::vioctl_retval (this, ret);
      return ret;
    }
#pragma GCC diagnostic pop

    void
    device::sync (void)
    {
      instrumentation::posix::device::sync (this);

#if defined(OS_TRACE_POSIX_IO_DEVICE)
      trace::printf ("device::%s() @%p\n", __func__, this);
#endif

      if (impl ().open_count_ == 0)
        {
          errno = EBADF; // Not opened.
          instrumentation::posix::device::sync_return (this);
          return;
        }

      impl ().do_sync ();

      instrumentation::posix::device::sync_return (this);
    }

    // ------------------------------------------------------------------------

    bool
    device::match_name (const char* name) const
    {
      assert (name != nullptr);
      assert (name_ != nullptr);

      // #pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
      return (std::strcmp (name, name_) == 0);
    }

    // ========================================================================

    device_impl::device_impl (void)
    {
#if defined(OS_TRACE_POSIX_IO_DEVICE)
      trace::printf ("device_impl::%s()=%p\n", __func__, this);
#endif
    }

    device_impl::~device_impl ()
    {
#if defined(OS_TRACE_POSIX_IO_DEVICE)
      trace::printf ("device_impl::%s() @%p\n", __func__, this);
#endif
    }

    // ------------------------------------------------------------------------

    bool
    device_impl::do_is_opened (void)
    {
      return (open_count_ > 0);
    }

    // ========================================================================

  } /* namespace posix */
} /* namespace os */

// ----------------------------------------------------------------------------
