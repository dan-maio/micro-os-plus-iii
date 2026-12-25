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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_KEY_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_KEY_ALIASES_H_

// ----------------------------------------------------------------------------

// The aliases must be in the same compilation unit as the names they
// alias, so this header is included at the end of the source file, for
// the cross builds with a hosted C library.

#include <cmsis-plus/posix-layer/standard/pthread.h>

#pragma GCC diagnostic push
#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif // defined(__GNUC__) && !defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  int __attribute__ ((weak, alias ("__posix_pthread_key_create")))
  pthread_key_create (pthread_key_t* key, void (*destructor) (void*));

  int __attribute__ ((weak, alias ("__posix_pthread_key_delete")))
  pthread_key_delete (pthread_key_t key);

  void* __attribute__ ((weak, alias ("__posix_pthread_getspecific")))
  pthread_getspecific (pthread_key_t key);

  int __attribute__ ((weak, alias ("__posix_pthread_setspecific")))
  pthread_setspecific (pthread_key_t key, const void* value);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_KEY_ALIASES_H_ */

// ----------------------------------------------------------------------------
