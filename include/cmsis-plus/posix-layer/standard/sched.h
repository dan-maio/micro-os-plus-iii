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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_SCHED_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_SCHED_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/os-versions.h>

/**
 * @file
 * @brief Replacement of the `<sched.h>` header of the toolchain.
 *
 * @details
 * Newlib declares the scheduling functions only if
 * `_POSIX_PRIORITY_SCHEDULING` is defined. When the layer is enabled,
 * this header defines it, and then includes the header of the toolchain,
 * which declares the functions; otherwise it only forwards to it.
 */

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

#include <sys/features.h>

#if !defined(_POSIX_PRIORITY_SCHEDULING)
#define _POSIX_PRIORITY_SCHEDULING 200809L
#endif

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <sched.h>
#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_SCHED_H_ */

// ----------------------------------------------------------------------------
