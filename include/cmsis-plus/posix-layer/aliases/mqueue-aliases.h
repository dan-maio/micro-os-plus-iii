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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_MQUEUE_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_MQUEUE_ALIASES_H_

// ----------------------------------------------------------------------------

// The aliases must be in the same compilation unit as the names they
// alias, so this header is included at the end of the source file, for
// the cross builds with a hosted C library.

#include <mqueue.h>

#pragma GCC diagnostic push
#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif // defined(__GNUC__) && !defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  mqd_t __attribute__ ((weak, alias ("__posix_mq_open")))
  mq_open (const char* name, int oflag, ...);

  int __attribute__ ((weak, alias ("__posix_mq_close")))
  mq_close (mqd_t mqdes);

  int __attribute__ ((weak, alias ("__posix_mq_unlink")))
  mq_unlink (const char* name);

  int __attribute__ ((weak, alias ("__posix_mq_getattr")))
  mq_getattr (mqd_t mqdes, struct mq_attr* mqstat);

  int __attribute__ ((weak, alias ("__posix_mq_setattr")))
  mq_setattr (mqd_t mqdes, const struct mq_attr* mqstat,
              struct mq_attr* omqstat);

  int __attribute__ ((weak, alias ("__posix_mq_send")))
  mq_send (mqd_t mqdes, const char* msg_ptr, size_t msg_len,
           unsigned msg_prio);

  ssize_t __attribute__ ((weak, alias ("__posix_mq_receive")))
  mq_receive (mqd_t mqdes, char* msg_ptr, size_t msg_len, unsigned* msg_prio);

  int __attribute__ ((weak, alias ("__posix_mq_timedsend")))
  mq_timedsend (mqd_t mqdes, const char* msg_ptr, size_t msg_len,
                unsigned msg_prio, const struct timespec* abstime);

  ssize_t __attribute__ ((weak, alias ("__posix_mq_timedreceive")))
  mq_timedreceive (mqd_t mqdes, char* msg_ptr, size_t msg_len,
                   unsigned* msg_prio, const struct timespec* abstime);

  int __attribute__ ((weak, alias ("__posix_mq_notify")))
  mq_notify (mqd_t mqdes, const struct sigevent* notification);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_MQUEUE_ALIASES_H_ */

// ----------------------------------------------------------------------------
