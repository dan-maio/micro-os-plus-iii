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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_MQUEUE_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_MQUEUE_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/os-versions.h>

/**
 * @file
 * @brief The `<mqueue.h>` header of the POSIX layer.
 *
 * @details
 * Newlib has no such header. The functions are weak aliases of the
 * prefixed functions of the layer, which are not implemented. On a host,
 * the header of the host is used.
 */

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

#define mq_attr __posix_mq_attr

#include <cmsis-plus/posix-layer/mqueue.h>

typedef __posix_mqd_t mqd_t;

#ifdef __cplusplus
extern "C"
{
#endif

  mqd_t
  mq_open (const char* name, int oflag, ...);

  int
  mq_close (mqd_t mqdes);

  int
  mq_unlink (const char* name);

  int
  mq_getattr (mqd_t mqdes, struct mq_attr* mqstat);

  int
  mq_setattr (mqd_t mqdes, const struct mq_attr* mqstat,
              struct mq_attr* omqstat);

  int
  mq_send (mqd_t mqdes, const char* msg_ptr, size_t msg_len,
           unsigned msg_prio);

  ssize_t
  mq_receive (mqd_t mqdes, char* msg_ptr, size_t msg_len, unsigned* msg_prio);

  int
  mq_timedsend (mqd_t mqdes, const char* msg_ptr, size_t msg_len,
                unsigned msg_prio, const struct timespec* abstime);

  ssize_t
  mq_timedreceive (mqd_t mqdes, char* msg_ptr, size_t msg_len,
                   unsigned* msg_prio, const struct timespec* abstime);

  int
  mq_notify (mqd_t mqdes, const struct sigevent* notification);

#ifdef __cplusplus
}
#endif

#else

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <mqueue.h>
#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_MQUEUE_H_ */

// ----------------------------------------------------------------------------
