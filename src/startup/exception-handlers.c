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

// The reset entry and the exception handlers depend on the architecture, so
// their definitions are in a header of the port, included only here. When
// they are supplied by the device, the header contains only a comment.
// The native builds do not have them.

#include <cmsis-plus/os-versions.h>

#if defined(OS_IS_CROSS_BUILD) && !defined(OS_HAS_PORT_STARTUP)
#include <cmsis-plus/rtos/port/exception-handlers.h>
#endif // defined(OS_IS_CROSS_BUILD) && !defined(OS_HAS_PORT_STARTUP)

// ----------------------------------------------------------------------------
