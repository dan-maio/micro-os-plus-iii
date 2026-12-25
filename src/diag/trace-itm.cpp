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

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wempty-translation-unit"
#endif

// ----------------------------------------------------------------------------

#include <cmsis-plus/os-bare-metal.h>

#if defined(OS_BARE_METAL)

// ----------------------------------------------------------------------------

#if defined(TRACE)

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_USE_TRACE_ITM)

// The implementation is supplied by the port; only the Cortex-M one has it.
#include <cmsis-plus/rtos/port/trace-itm.h>

#endif /* defined(OS_USE_TRACE_ITM) */
#endif /* defined(TRACE) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_BARE_METAL) */
