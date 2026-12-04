/*
 * stdout-buffering.cpp - line-buffered stdout for every native test.
 *
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2026 Dan. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software
 * for any purpose is hereby granted, under the terms of the MIT license.
 *
 * Under CTest, stdout is a pipe, which the C library buffers fully: a test
 * killed at its timeout loses every line it printed with printf(), and the
 * lines it did print come out of order with the trace, which writes
 * directly. The portable tests already set line buffering in
 * os_startup_initialize_hardware() (platform-support.cpp); the board's own
 * tests (tests/) have their own main() and did not. This board source is
 * compiled into every native test, so the setting is made here, before
 * main().
 */

// ----------------------------------------------------------------------------

#include <cstdio>

// ----------------------------------------------------------------------------

namespace
{
  /**
   * @brief Make stdout line-buffered before main() runs.
   *
   * @details
   * A static constructor, so it runs before any test code, whichever main()
   * the test has. Repeating the setting later (platform-support.cpp) is
   * harmless.
   */
  __attribute__ ((constructor)) void
  line_buffered_stdout (void)
  {
    std::setvbuf (stdout, nullptr, _IOLBF, 0);
  }
} // namespace

// ----------------------------------------------------------------------------
