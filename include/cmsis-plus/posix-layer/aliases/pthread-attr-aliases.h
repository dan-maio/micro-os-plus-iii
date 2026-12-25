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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_ATTR_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_ATTR_ALIASES_H_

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

  int __attribute__ ((weak, alias ("__posix_pthread_attr_init")))
  pthread_attr_init (pthread_attr_t* attr);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_destroy")))
  pthread_attr_destroy (pthread_attr_t* attr);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_getdetachstate")))
  pthread_attr_getdetachstate (const pthread_attr_t* attr, int* detachstate);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_setdetachstate")))
  pthread_attr_setdetachstate (pthread_attr_t* attr, int detachstate);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_getschedparam")))
  pthread_attr_getschedparam (const pthread_attr_t* attr,
                              struct sched_param* param);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_setschedparam")))
  pthread_attr_setschedparam (pthread_attr_t* attr,
                              const struct sched_param* param);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_getschedpolicy")))
  pthread_attr_getschedpolicy (const pthread_attr_t* attr, int* policy);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_setschedpolicy")))
  pthread_attr_setschedpolicy (pthread_attr_t* attr, int policy);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_getinheritsched")))
  pthread_attr_getinheritsched (const pthread_attr_t* attr, int* inheritsched);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_setinheritsched")))
  pthread_attr_setinheritsched (pthread_attr_t* attr, int inheritsched);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_getscope")))
  pthread_attr_getscope (const pthread_attr_t* attr, int* scope);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_setscope")))
  pthread_attr_setscope (pthread_attr_t* attr, int scope);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_getstacksize")))
  pthread_attr_getstacksize (const pthread_attr_t* attr, size_t* stacksize);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_setstacksize")))
  pthread_attr_setstacksize (pthread_attr_t* attr, size_t stacksize);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_getstack")))
  pthread_attr_getstack (const pthread_attr_t* attr, void** stackaddr,
                         size_t* stacksize);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_setstack")))
  pthread_attr_setstack (pthread_attr_t* attr, void* stackaddr,
                         size_t stacksize);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_getguardsize")))
  pthread_attr_getguardsize (const pthread_attr_t* attr, size_t* guardsize);

  int __attribute__ ((weak, alias ("__posix_pthread_attr_setguardsize")))
  pthread_attr_setguardsize (pthread_attr_t* attr, size_t guardsize);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_ATTR_ALIASES_H_ */

// ----------------------------------------------------------------------------
