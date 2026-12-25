/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2015-2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

#ifndef CMSIS_PLUS_POSIX_STROPTS_H_
#define CMSIS_PLUS_POSIX_STROPTS_H_

// ----------------------------------------------------------------------------

#include <unistd.h>

#if defined(_POSIX_VERSION)
#include_next <stropts.h>
// #include <sys/ioctl.h>
#else

#ifdef __cplusplus
extern "C"
{
#endif

  // --------------------------------------------------------------------------

  // Removed from POSIX.1-2024 (Issue 8), with the STREAMS, kept for the
  // devices.
  int
  ioctl (int fildes, int request, ...);

  // --------------------------------------------------------------------------

#ifdef __cplusplus
}
#endif

#endif /* defined(_POSIX_VERSION) */

#endif /* CMSIS_PLUS_POSIX_STROPTS_H_ */
