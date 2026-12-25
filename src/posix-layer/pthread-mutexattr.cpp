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

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/pthread.h>
#include <cmsis-plus/rtos/os.h>

#include <cerrno>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
// The casts are needed where the types have other sizes (32-bit targets).
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif // defined(__GNUC__) && !defined(__clang__)

// ----------------------------------------------------------------------------

using namespace os;

// The values of the layer are those of the core.
static_assert (__POSIX_PTHREAD_MUTEX_NORMAL == rtos::mutex::type::normal,
               "the mutex types must match");
static_assert (__POSIX_PTHREAD_MUTEX_ERRORCHECK
                   == rtos::mutex::type::errorcheck,
               "the mutex types must match");
static_assert (__POSIX_PTHREAD_MUTEX_RECURSIVE == rtos::mutex::type::recursive,
               "the mutex types must match");
static_assert (__POSIX_PTHREAD_PRIO_NONE == rtos::mutex::protocol::none,
               "the mutex protocols must match");
static_assert (__POSIX_PTHREAD_PRIO_INHERIT == rtos::mutex::protocol::inherit,
               "the mutex protocols must match");
static_assert (__POSIX_PTHREAD_PRIO_PROTECT == rtos::mutex::protocol::protect,
               "the mutex protocols must match");

static_assert (__POSIX_PTHREAD_MUTEX_STALLED
                   == rtos::mutex::robustness::stalled,
               "the mutex robustness values must match");
static_assert (__POSIX_PTHREAD_MUTEX_ROBUST == rtos::mutex::robustness::robust,
               "the mutex robustness values must match");
static_assert (__POSIX_SCHED_PRIORITY_MIN == rtos::thread::priority::lowest,
               "the priority range must match");
static_assert (__POSIX_SCHED_PRIORITY_MAX == rtos::thread::priority::highest,
               "the priority range must match");

// ----------------------------------------------------------------------------

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#endif // defined(__clang__)

extern "C"
{
  /**
   * @brief Initialise a mutex attributes object.
   * @param [out] attr Pointer to the attributes object.
   * @retval 0 The attributes were initialised.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * The attributes have the type `PTHREAD_MUTEX_DEFAULT` and the protocol
   * `PTHREAD_PRIO_NONE`, as POSIX requires; the core default protocol is
   * `inherit`, so it is always set explicitly by the layer.
   */
  int
  __posix_pthread_mutexattr_init (__posix_pthread_mutexattr_t* attr)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    attr->type = __POSIX_PTHREAD_MUTEX_DEFAULT;
    attr->protocol = __POSIX_PTHREAD_PRIO_NONE;
    attr->robust = __POSIX_PTHREAD_MUTEX_STALLED;
    attr->prioceiling = __POSIX_SCHED_PRIORITY_MAX;
    return 0;
  }

  /**
   * @brief Destroy a mutex attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @retval 0 The attributes were destroyed.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * The attributes object has no resources, so the function only checks
   * the pointer. A mutex which was initialised with the attributes does
   * not depend on them.
   */
  int
  __posix_pthread_mutexattr_destroy (__posix_pthread_mutexattr_t* attr)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    return 0;
  }

  /**
   * @brief Get the type of the mutex attributes.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] type Pointer where to store the type.
   * @retval 0 The type was stored.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The type is one of `PTHREAD_MUTEX_NORMAL`, `PTHREAD_MUTEX_ERRORCHECK`,
   * and `PTHREAD_MUTEX_RECURSIVE`.
   */
  int
  __posix_pthread_mutexattr_gettype (const __posix_pthread_mutexattr_t* attr,
                                     int* type)
  {
    if (attr == nullptr || type == nullptr)
      {
        return EINVAL;
      }

    *type = attr->type;
    return 0;
  }

  /**
   * @brief Set the type of the mutex attributes.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] type The type of the mutex.
   * @retval 0 The type was set.
   * @retval EINVAL The pointer is null, or the type is not valid.
   *
   * @details
   * The type is one of `PTHREAD_MUTEX_NORMAL`, `PTHREAD_MUTEX_ERRORCHECK`,
   * and `PTHREAD_MUTEX_RECURSIVE`.
   */
  int
  __posix_pthread_mutexattr_settype (__posix_pthread_mutexattr_t* attr,
                                     int type)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    if (type != __POSIX_PTHREAD_MUTEX_NORMAL
        && type != __POSIX_PTHREAD_MUTEX_ERRORCHECK
        && type != __POSIX_PTHREAD_MUTEX_RECURSIVE)
      {
        return EINVAL;
      }

    attr->type = type;
    return 0;
  }

  /**
   * @brief Get the protocol of the mutex attributes.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] protocol Pointer where to store the protocol.
   * @retval 0 The protocol was stored.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The protocol is one of `PTHREAD_PRIO_NONE`, `PTHREAD_PRIO_INHERIT`,
   * and `PTHREAD_PRIO_PROTECT`.
   */
  int
  __posix_pthread_mutexattr_getprotocol (
      const __posix_pthread_mutexattr_t* attr, int* protocol)
  {
    if (attr == nullptr || protocol == nullptr)
      {
        return EINVAL;
      }

    *protocol = attr->protocol;
    return 0;
  }

  /**
   * @brief Set the protocol of the mutex attributes.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] protocol The protocol of the mutex.
   * @retval 0 The protocol was set.
   * @retval EINVAL The pointer is null, or the protocol is not valid.
   *
   * @details
   * The protocol is one of `PTHREAD_PRIO_NONE`, `PTHREAD_PRIO_INHERIT`,
   * and `PTHREAD_PRIO_PROTECT`. The priority ceiling of a mutex with the
   * protocol `PTHREAD_PRIO_PROTECT` is the highest priority, until the
   * attributes for it are added to the layer.
   */
  int
  __posix_pthread_mutexattr_setprotocol (__posix_pthread_mutexattr_t* attr,
                                         int protocol)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    if (protocol != __POSIX_PTHREAD_PRIO_NONE
        && protocol != __POSIX_PTHREAD_PRIO_INHERIT
        && protocol != __POSIX_PTHREAD_PRIO_PROTECT)
      {
        return EINVAL;
      }

    attr->protocol = protocol;
    return 0;
  }

  /**
   * @brief Get the robustness of a mutex attributes object.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] robust Pointer to the result.
   * @retval 0 The robustness was returned.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The robustness is `PTHREAD_MUTEX_STALLED`, the default, or
   * `PTHREAD_MUTEX_ROBUST`.
   */
  int
  __posix_pthread_mutexattr_getrobust (const __posix_pthread_mutexattr_t* attr,
                                       int* robust)
  {
    if (attr == nullptr || robust == nullptr)
      {
        return EINVAL;
      }

    *robust = attr->robust;
    return 0;
  }

  /**
   * @brief Set the robustness of a mutex attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] robust The new robustness.
   * @retval 0 The robustness was set.
   * @retval EINVAL The pointer is null, or the value is not valid.
   *
   * @details
   * A robust mutex reports `EOWNERDEAD` to the next owner when its owner
   * terminates while holding it.
   */
  int
  __posix_pthread_mutexattr_setrobust (__posix_pthread_mutexattr_t* attr,
                                       int robust)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    if (robust != __POSIX_PTHREAD_MUTEX_STALLED
        && robust != __POSIX_PTHREAD_MUTEX_ROBUST)
      {
        return EINVAL;
      }

    attr->robust = robust;
    return 0;
  }

  /**
   * @brief Get the priority ceiling of a mutex attributes object.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] prioceiling Pointer to the result.
   * @retval 0 The priority ceiling was returned.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The default is the highest priority of a thread.
   */
  int
  __posix_pthread_mutexattr_getprioceiling (
      const __posix_pthread_mutexattr_t* attr, int* prioceiling)
  {
    if (attr == nullptr || prioceiling == nullptr)
      {
        return EINVAL;
      }

    *prioceiling = attr->prioceiling;
    return 0;
  }

  /**
   * @brief Set the priority ceiling of a mutex attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] prioceiling The new priority ceiling.
   * @retval 0 The priority ceiling was set.
   * @retval EINVAL The pointer is null, or the priority is outside the
   *  range of the thread priorities.
   *
   * @details
   * The ceiling is used only by mutexes with the protocol
   * `PTHREAD_PRIO_PROTECT`.
   */
  int
  __posix_pthread_mutexattr_setprioceiling (__posix_pthread_mutexattr_t* attr,
                                            int prioceiling)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    if (prioceiling < __POSIX_SCHED_PRIORITY_MIN
        || prioceiling > __POSIX_SCHED_PRIORITY_MAX)
      {
        return EINVAL;
      }

    attr->prioceiling = prioceiling;
    return 0;
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/pthread-mutexattr-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
