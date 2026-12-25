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

#ifndef CMSIS_PLUS_POSIX_LAYER_MISSING_H_
#define CMSIS_PLUS_POSIX_LAYER_MISSING_H_

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief The mark of the functions which newlib declares, but which do not
 *  exist.
 */

/**
 * @brief Make the call of a function a compile error.
 * @param [in] message The text of the error.
 *
 * @details
 * Clang accepts `error` only on the first declaration, hence the other
 * attribute.
 */
#if defined(__clang__) // Clang only.
#define __POSIX_MISSING(message) __attribute__ ((__unavailable__ (message)))
#elif defined(__GNUC__) // GCC only.
#define __POSIX_MISSING(message) __attribute__ ((__error__ (message)))
#else
#define __POSIX_MISSING(message)
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_MISSING_H_ */

// ----------------------------------------------------------------------------
