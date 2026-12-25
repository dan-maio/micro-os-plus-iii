/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_UNISTD_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_UNISTD_ALIASES_H_

// ----------------------------------------------------------------------------

// The aliases must be in the same compilation unit as the names they
// alias, so this header is included at the end of the source file, for
// the cross builds with a hosted C library. The weak definition of
// `sysconf()` replaces that of newlib.

#include <sys/utsname.h>
#include <unistd.h>

#pragma GCC diagnostic push
#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif // defined(__GNUC__) && !defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  long __attribute__ ((weak, alias ("__posix_sysconf")))
  sysconf (int name);

  size_t __attribute__ ((weak, alias ("__posix_confstr")))
  confstr (int name, char* buf, size_t len);

  int __attribute__ ((weak, alias ("__posix_uname")))
  uname (struct utsname* name);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_UNISTD_ALIASES_H_ */

// ----------------------------------------------------------------------------
