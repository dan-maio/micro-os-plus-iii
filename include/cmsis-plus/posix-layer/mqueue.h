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

#ifndef CMSIS_PLUS_POSIX_LAYER_MQUEUE_H_
#define CMSIS_PLUS_POSIX_LAYER_MQUEUE_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

#include <signal.h>
#include <sys/types.h>
#include <time.h>

/**
 * @file
 * @brief The message queues of the POSIX layer.
 *
 * @details
 * They are **not implemented**; all the functions return -1, with `errno`
 * set to `ENOSYS`, so the programs which use them link.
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
   * @brief A message queue descriptor.
   */
  typedef int __posix_mqd_t;

  /**
   * @brief The attributes of a message queue.
   */
  struct __posix_mq_attr
  {
    /** @brief The flags. */
    long mq_flags;
    /** @brief The maximum number of messages. */
    long mq_maxmsg;
    /** @brief The maximum size of a message. */
    long mq_msgsize;
    /** @brief The number of messages in the queue. */
    long mq_curmsgs;
  };

  __posix_mqd_t
  __posix_mq_open (const char* name, int oflag, ...);

  int
  __posix_mq_close (__posix_mqd_t mqdes);

  int
  __posix_mq_unlink (const char* name);

  int
  __posix_mq_getattr (__posix_mqd_t mqdes, struct __posix_mq_attr* mqstat);

  int
  __posix_mq_setattr (__posix_mqd_t mqdes,
                      const struct __posix_mq_attr* mqstat,
                      struct __posix_mq_attr* omqstat);

  int
  __posix_mq_send (__posix_mqd_t mqdes, const char* msg_ptr, size_t msg_len,
                   unsigned msg_prio);

  ssize_t
  __posix_mq_receive (__posix_mqd_t mqdes, char* msg_ptr, size_t msg_len,
                      unsigned* msg_prio);

  int
  __posix_mq_timedsend (__posix_mqd_t mqdes, const char* msg_ptr,
                        size_t msg_len, unsigned msg_prio,
                        const struct timespec* abstime);

  ssize_t
  __posix_mq_timedreceive (__posix_mqd_t mqdes, char* msg_ptr, size_t msg_len,
                           unsigned* msg_prio, const struct timespec* abstime);

  int
  __posix_mq_notify (__posix_mqd_t mqdes, const struct sigevent* notification);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_MQUEUE_H_ */

// ----------------------------------------------------------------------------
