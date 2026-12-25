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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_MUTEXATTR_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_MUTEXATTR_ALIASES_H_

// ----------------------------------------------------------------------------

// The aliases must be in the same compilation unit as the names they
// alias, so this header is included at the end of the source file, for
// the cross builds with a hosted C library.

#include <cmsis-plus/posix-layer/standard/pthread.h>

#ifdef __cplusplus
extern "C"
{
#endif

  int __attribute__ ((weak, alias ("__posix_pthread_mutexattr_init")))
  pthread_mutexattr_init (pthread_mutexattr_t* attr);

  int __attribute__ ((weak, alias ("__posix_pthread_mutexattr_destroy")))
  pthread_mutexattr_destroy (pthread_mutexattr_t* attr);

  int __attribute__ ((weak, alias ("__posix_pthread_mutexattr_gettype")))
  pthread_mutexattr_gettype (const pthread_mutexattr_t* attr, int* type);

  int __attribute__ ((weak, alias ("__posix_pthread_mutexattr_settype")))
  pthread_mutexattr_settype (pthread_mutexattr_t* attr, int type);

  int __attribute__ ((weak, alias ("__posix_pthread_mutexattr_getprotocol")))
  pthread_mutexattr_getprotocol (const pthread_mutexattr_t* attr,
                                 int* protocol);

  int __attribute__ ((weak, alias ("__posix_pthread_mutexattr_setprotocol")))
  pthread_mutexattr_setprotocol (pthread_mutexattr_t* attr, int protocol);

  int __attribute__ ((weak, alias ("__posix_pthread_mutexattr_getrobust")))
  pthread_mutexattr_getrobust (const pthread_mutexattr_t* attr, int* robust);

  int __attribute__ ((weak, alias ("__posix_pthread_mutexattr_setrobust")))
  pthread_mutexattr_setrobust (pthread_mutexattr_t* attr, int robust);

  int __attribute__ ((weak,
                      alias ("__posix_pthread_mutexattr_getprioceiling")))
  pthread_mutexattr_getprioceiling (const pthread_mutexattr_t* attr,
                                    int* prioceiling);

  int __attribute__ ((weak,
                      alias ("__posix_pthread_mutexattr_setprioceiling")))
  pthread_mutexattr_setprioceiling (pthread_mutexattr_t* attr,
                                    int prioceiling);

#ifdef __cplusplus
}
#endif

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_MUTEXATTR_ALIASES_H_ */

// ----------------------------------------------------------------------------
