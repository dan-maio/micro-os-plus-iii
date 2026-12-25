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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_MMAN_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_MMAN_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/os-versions.h>

/**
 * @file
 * @brief The `<sys/mman.h>` header of the POSIX layer.
 *
 * @details
 * Newlib has no such header, so, when the layer is enabled, this header
 * declares the memory locking functions, which are weak aliases of the
 * prefixed functions of the layer. They are not implemented, and fail
 * with `ENOSYS`. The memory mapping functions are not provided. On a
 * host, the header of the host is used.
 */

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

// ----------------------------------------------------------------------------

#include <stddef.h>

#include <cmsis-plus/posix-layer/types.h>

#define MCL_CURRENT __POSIX_MCL_CURRENT
#define MCL_FUTURE __POSIX_MCL_FUTURE

#ifdef __cplusplus
extern "C"
{
#endif

  int
  mlock (const void* addr, size_t len);

  int
  munlock (const void* addr, size_t len);

  int
  mlockall (int flags);

  int
  munlockall (void);

#ifdef __cplusplus
}
#endif

// ----------------------------------------------------------------------------

#else

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <sys/mman.h>
#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_MMAN_H_ */

// ----------------------------------------------------------------------------
