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

// No include guard. The `<limits.h>` of GCC reaches that of the C library
// through `#include_next`, which finds this header again, and it must
// forward again, otherwise the limits of the C library are lost. The
// definitions can be repeated.

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/os-versions.h>

/**
 * @file
 * @brief Replacement of the `<limits.h>` header of the toolchain.
 *
 * @details
 * Newlib defines no limit of the layer. The limits without a fixed
 * maximum, like the numbers of threads, semaphores, and timers, remain
 * undefined, as POSIX allows.
 */

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <limits.h>
#pragma GCC diagnostic pop

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

#include <cmsis-plus/posix-layer/types.h>

#undef DELAYTIMER_MAX
#define DELAYTIMER_MAX __POSIX_DELAYTIMER_MAX
#undef PTHREAD_DESTRUCTOR_ITERATIONS
#define PTHREAD_DESTRUCTOR_ITERATIONS __POSIX_PTHREAD_DESTRUCTOR_ITERATIONS
#undef PTHREAD_KEYS_MAX
#define PTHREAD_KEYS_MAX OS_INTEGER_POSIX_LAYER_KEYS_MAX
#undef PTHREAD_STACK_MIN
#define PTHREAD_STACK_MIN __POSIX_PTHREAD_STACK_MIN
#undef SEM_VALUE_MAX
#define SEM_VALUE_MAX __POSIX_SEM_VALUE_MAX

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

// ----------------------------------------------------------------------------
