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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS__PTHREADTYPES_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS__PTHREADTYPES_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

/**
 * @file
 * @brief Replacement of the `<sys/_pthreadtypes.h>` header of newlib.
 *
 * @details
 * Newlib defines the `pthread_*` types as integers, which conflict with the
 * types of the POSIX layer. When the layer is enabled, this header, which
 * must precede the one of newlib on the include path, defines the types
 * of the layer under the standard names; otherwise it forwards to the
 * header of the toolchain.
 */

#include <cmsis-plus/os-versions.h>

// On a host, the C library defines the standard names, and the tests use
// `posix-layer/redefinitions.h`, so the header of the host is used.
#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/types.h>

// Newlib defines the other types of the header, and the constants, so
// include it, with the types of the layer renamed out of the way.
#define pthread_mutex_t __newlib_pthread_mutex_t
#define pthread_mutexattr_t __newlib_pthread_mutexattr_t
#define pthread_t __newlib_pthread_t
#define pthread_attr_t __newlib_pthread_attr_t
#define pthread_cond_t __newlib_pthread_cond_t
#define pthread_condattr_t __newlib_pthread_condattr_t
#define pthread_once_t __newlib_pthread_once_t
#define pthread_key_t __newlib_pthread_key_t
#define pthread_barrier_t __newlib_pthread_barrier_t
#define pthread_barrierattr_t __newlib_pthread_barrierattr_t
#define pthread_rwlock_t __newlib_pthread_rwlock_t
#define pthread_rwlockattr_t __newlib_pthread_rwlockattr_t
#define pthread_spinlock_t __newlib_pthread_spinlock_t

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <sys/_pthreadtypes.h>
#pragma GCC diagnostic pop

#undef pthread_mutex_t
#undef pthread_mutexattr_t
#undef pthread_t
#undef pthread_attr_t
#undef pthread_cond_t
#undef pthread_condattr_t
#undef pthread_once_t
#undef pthread_key_t
#undef pthread_barrier_t
#undef pthread_barrierattr_t
#undef pthread_rwlock_t
#undef pthread_rwlockattr_t
#undef pthread_spinlock_t

#ifdef __cplusplus
extern "C"
{
#endif

  typedef __posix_pthread_mutex_t pthread_mutex_t;
  typedef __posix_pthread_mutexattr_t pthread_mutexattr_t;
  typedef __posix_pthread_t pthread_t;
  typedef __posix_pthread_attr_t pthread_attr_t;
  typedef __posix_pthread_cond_t pthread_cond_t;
  typedef __posix_pthread_condattr_t pthread_condattr_t;
  typedef __posix_pthread_once_t pthread_once_t;
  typedef __posix_pthread_key_t pthread_key_t;
  typedef __posix_pthread_barrier_t pthread_barrier_t;
  typedef __posix_pthread_barrierattr_t pthread_barrierattr_t;
  typedef __posix_pthread_rwlock_t pthread_rwlock_t;
  typedef __posix_pthread_rwlockattr_t pthread_rwlockattr_t;
  typedef __posix_pthread_spinlock_t pthread_spinlock_t;

#ifdef __cplusplus
}
#endif

// ----------------------------------------------------------------------------

#else

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <sys/_pthreadtypes.h>
#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS__PTHREADTYPES_H_ */

// ----------------------------------------------------------------------------
