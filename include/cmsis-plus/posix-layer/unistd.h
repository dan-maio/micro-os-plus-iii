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

#ifndef CMSIS_PLUS_POSIX_LAYER_UNISTD_H_
#define CMSIS_PLUS_POSIX_LAYER_UNISTD_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

#include <stddef.h>
#include <sys/utsname.h>
#include <unistd.h>

/**
 * @file
 * @brief The functions of the POSIX layer which report the system.
 */

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#elif defined(__GNUC__) && defined(__cplusplus) // GCC C++ only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @brief Get the value of an option or of a limit.
   * @param [in] name One of the `_SC_` constants.
   * @return The value; `-1` if the option is not supported, or the limit
   *  has no fixed value, with `errno` unchanged; `-1` with `errno` set to
   *  `EINVAL` for a name which is not known.
   */
  long
  __posix_sysconf (int name);

  /**
   * @brief Get a configuration string.
   * @param [in] name One of the `_CS_` constants.
   * @param [out] buf Pointer to the buffer, or `nullptr`.
   * @param [in] len The size of the buffer.
   * @return Always zero, since no string has a value; `errno` is set to
   *  `EINVAL` for a name which is not known.
   *
   * @details
   * The only name known is `_CS_PATH`.
   */
  size_t
  __posix_confstr (int name, char* buf, size_t len);

  /**
   * @brief Get the names of the system.
   * @param [out] name Pointer to the structure to fill.
   * @retval 0 The names were stored.
   * @retval -1 The pointer is null; `errno` is `EFAULT`.
   */
  int
  __posix_uname (struct utsname* name);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_UNISTD_H_ */

// ----------------------------------------------------------------------------
