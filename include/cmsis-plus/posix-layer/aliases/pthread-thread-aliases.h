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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_THREAD_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_THREAD_ALIASES_H_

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

  int __attribute__ ((weak, alias ("__posix_pthread_create")))
  pthread_create (pthread_t* thread, const pthread_attr_t* attr,
                  void* (*start_routine) (void*), void* arg);

  int __attribute__ ((weak, alias ("__posix_pthread_detach")))
  pthread_detach (pthread_t thread);

  int __attribute__ ((weak, alias ("__posix_pthread_equal")))
  pthread_equal (pthread_t thread1, pthread_t thread2);

  void __attribute__ ((weak, alias ("__posix_pthread_exit")))
  pthread_exit (void* value_ptr) __attribute__ ((noreturn));

  int __attribute__ ((weak, alias ("__posix_pthread_join")))
  pthread_join (pthread_t thread, void** value_ptr);

  pthread_t __attribute__ ((weak, alias ("__posix_pthread_self")))
  pthread_self (void);

  int __attribute__ ((weak, alias ("__posix_pthread_getschedparam")))
  pthread_getschedparam (pthread_t thread, int* policy,
                         struct sched_param* param);

  int __attribute__ ((weak, alias ("__posix_pthread_getcpuclockid")))
  pthread_getcpuclockid (pthread_t thread, clockid_t* clock_id);

  int __attribute__ ((weak, alias ("__posix_pthread_setschedparam")))
  pthread_setschedparam (pthread_t thread, int policy,
                         const struct sched_param* param);

  int __attribute__ ((weak, alias ("__posix_pthread_setschedprio")))
  pthread_setschedprio (pthread_t thread, int prio);

  int __attribute__ ((weak, alias ("__posix_pthread_getconcurrency")))
  pthread_getconcurrency (void);

  int __attribute__ ((weak, alias ("__posix_pthread_setconcurrency")))
  pthread_setconcurrency (int new_level);

  int __attribute__ ((weak, alias ("__posix_pthread_once")))
  pthread_once (pthread_once_t* once_control, void (*init_routine) (void));

  int __attribute__ ((weak, alias ("__posix_pthread_atfork")))
  pthread_atfork (void (*prepare) (void), void (*parent) (void),
                  void (*child) (void));

  int __attribute__ ((weak, alias ("__posix_pthread_cancel")))
  pthread_cancel (pthread_t thread);

  int __attribute__ ((weak, alias ("__posix_pthread_setcancelstate")))
  pthread_setcancelstate (int state, int* oldstate);

  int __attribute__ ((weak, alias ("__posix_pthread_setcanceltype")))
  pthread_setcanceltype (int type, int* oldtype);

  void __attribute__ ((weak, alias ("__posix_pthread_testcancel")))
  pthread_testcancel (void);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_THREAD_ALIASES_H_ */

// ----------------------------------------------------------------------------
