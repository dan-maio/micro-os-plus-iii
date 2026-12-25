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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_TIME_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_TIME_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/os-versions.h>

/**
 * @file
 * @brief Replacement of the `<time.h>` header of the toolchain.
 *
 * @details
 * Newlib declares the clock functions and the identifiers of the clocks
 * only if `_POSIX_TIMERS`, `_POSIX_CLOCK_SELECTION`, and
 * `_POSIX_MONOTONIC_CLOCK` are defined, which depends on the standard
 * selected by the compiler. When the layer is enabled, this header defines
 * them, which tells the applications that the options are available, and
 * then includes the header of the toolchain; otherwise it only forwards to
 * it.
 */

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

// Let the toolchain define the options that it supports, to define only
// the missing ones.
#include <sys/features.h>

#if !defined(_POSIX_TIMERS)
#define _POSIX_TIMERS 200809L
#endif
#if !defined(_POSIX_CLOCK_SELECTION)
#define _POSIX_CLOCK_SELECTION 200809L
#endif
#if !defined(_POSIX_MONOTONIC_CLOCK)
#define _POSIX_MONOTONIC_CLOCK 200809L
#endif
#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) \
    && !defined(_POSIX_THREAD_CPUTIME)
#define _POSIX_THREAD_CPUTIME 200809L
#endif

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <time.h>
#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_TIME_H_ */

// ----------------------------------------------------------------------------
