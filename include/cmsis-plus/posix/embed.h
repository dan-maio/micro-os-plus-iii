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

#ifndef CMSIS_PLUS_POSIX_EMBED_H_
#define CMSIS_PLUS_POSIX_EMBED_H_

// ----------------------------------------------------------------------------

#include <unistd.h>

#if !defined(_POSIX_VERSION)

#ifdef __cplusplus
extern "C"
{
#endif

  // --------------------------------------------------------------------------

  // The request is an `int`, as in `stropts.h` and in the implementation
  // (`__posix_ioctl()`), which pass it to the devices; glibc uses an
  // `unsigned long`, but its toolchain defines `_POSIX_VERSION`.
  int __attribute__ ((weak))
  ioctl (int fildes, int request, ...);

  void
  sync (void);

  // --------------------------------------------------------------------------

#ifdef __cplusplus
}
#endif

#endif /* !defined(_POSIX_VERSION) */

#endif /* CMSIS_PLUS_POSIX_EMBED_H_ */
