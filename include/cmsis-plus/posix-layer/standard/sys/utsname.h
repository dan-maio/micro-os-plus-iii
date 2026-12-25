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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_UTSNAME_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_UTSNAME_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/os-versions.h>

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

/**
 * @file
 * @brief The `<sys/utsname.h>` header, which newlib does not have.
 */

/**
 * @brief The size of the members of `struct utsname`.
 */
#define __POSIX_UTSNAME_LENGTH 32

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @brief The names of the system.
   */
  struct utsname
  {
    /** @brief The name of the operating system. */
    char sysname[__POSIX_UTSNAME_LENGTH];
    /** @brief The name of the node. */
    char nodename[__POSIX_UTSNAME_LENGTH];
    /** @brief The release of the operating system. */
    char release[__POSIX_UTSNAME_LENGTH];
    /** @brief The version of the release. */
    char version[__POSIX_UTSNAME_LENGTH];
    /** @brief The type of the hardware. */
    char machine[__POSIX_UTSNAME_LENGTH];
  };

  int
  uname (struct utsname* name);

#ifdef __cplusplus
}
#endif

#else

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <sys/utsname.h>
#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_UTSNAME_H_ */

// ----------------------------------------------------------------------------
