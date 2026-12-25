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
#include <memory>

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

// ----------------------------------------------------------------------------

#if defined(OS_IS_CROSS_BUILD)
static_assert (__POSIX_PTHREAD_STACK_MIN >= rtos::port::stack::min_size_bytes,
               "PTHREAD_STACK_MIN is below the minimum of the port");
#endif // defined(OS_IS_CROSS_BUILD)

// The values of the layer are those of the core.
static_assert (__POSIX_SCHED_PRIORITY_MIN == rtos::thread::priority::lowest,
               "the priority range must match");
static_assert (__POSIX_SCHED_PRIORITY_MAX == rtos::thread::priority::highest,
               "the priority range must match");

// ----------------------------------------------------------------------------

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__clang__)

extern "C"
{
  /**
   * @brief Initialise a thread attributes object.
   * @param [out] attr Pointer to the attributes object.
   * @retval 0 The attributes were initialised.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * The defaults are a joinable thread, which inherits the scheduling
   * of its creator, with the scope `PTHREAD_SCOPE_SYSTEM`, the policy
   * `SCHED_RR`, the default stack size, and a stack allocated by the
   * system.
   */
  int
  __posix_pthread_attr_init (__posix_pthread_attr_t* attr)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    attr->stackaddr = nullptr;
    attr->stacksize = 0;
    attr->detachstate = __POSIX_PTHREAD_CREATE_JOINABLE;
    attr->inheritsched = __POSIX_PTHREAD_INHERIT_SCHED;
    attr->schedpolicy = __POSIX_SCHED_RR;
    attr->priority = static_cast<int> (rtos::thread::priority::normal);
    attr->scope = __POSIX_PTHREAD_SCOPE_SYSTEM;
    return 0;
  }

  /**
   * @brief Destroy a thread attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @retval 0 The attributes were destroyed.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * There is nothing to release.
   */
  int
  __posix_pthread_attr_destroy (__posix_pthread_attr_t* attr)
  {
    return attr == nullptr ? EINVAL : 0;
  }

  /**
   * @brief Get the detach state of a thread attributes object.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] detachstate Pointer to the result.
   * @retval 0 The value was returned.
   * @retval EINVAL A pointer is null.
   */
  int
  __posix_pthread_attr_getdetachstate (const __posix_pthread_attr_t* attr,
                                       int* detachstate)
  {
    if (attr == nullptr || detachstate == nullptr)
      {
        return EINVAL;
      }

    *detachstate = attr->detachstate;
    return 0;
  }

  /**
   * @brief Set the detach state of a thread attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] detachstate The new detach state.
   * @retval 0 The value was set.
   * @retval EINVAL The pointer is null, or the value is not valid.
   */
  int
  __posix_pthread_attr_setdetachstate (__posix_pthread_attr_t* attr,
                                       int detachstate)
  {
    if (attr == nullptr
        || (detachstate != __POSIX_PTHREAD_CREATE_JOINABLE
            && detachstate != __POSIX_PTHREAD_CREATE_DETACHED))
      {
        return EINVAL;
      }

    attr->detachstate = detachstate;
    return 0;
  }

  /**
   * @brief Get the scheduling parameters of a thread attributes object.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] param Pointer to the result.
   * @retval 0 The value was returned.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The priority is the one of the core, in the range of
   * `__POSIX_SCHED_PRIORITY_MIN` to `__POSIX_SCHED_PRIORITY_MAX`.
   */
  int
  __posix_pthread_attr_getschedparam (const __posix_pthread_attr_t* attr,
                                      struct sched_param* param)
  {
    if (attr == nullptr || param == nullptr)
      {
        return EINVAL;
      }

    param->sched_priority = attr->priority;
    return 0;
  }

  /**
   * @brief Set the scheduling parameters of a thread attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] param Pointer to the new parameters.
   * @retval 0 The value was set.
   * @retval EINVAL A pointer is null, or the priority is outside the
   *  range of the thread priorities.
   *
   * @details
   * The priority is used only if the attribute `inheritsched` is
   * `PTHREAD_EXPLICIT_SCHED`.
   */
  int
  __posix_pthread_attr_setschedparam (__posix_pthread_attr_t* attr,
                                      const struct sched_param* param)
  {
    if (attr == nullptr || param == nullptr)
      {
        return EINVAL;
      }

    if (param->sched_priority < __POSIX_SCHED_PRIORITY_MIN
        || param->sched_priority > __POSIX_SCHED_PRIORITY_MAX)
      {
        return EINVAL;
      }

    attr->priority = param->sched_priority;
    return 0;
  }

  /**
   * @brief Get the scheduling policy of a thread attributes object.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] policy Pointer to the result.
   * @retval 0 The value was returned.
   * @retval EINVAL A pointer is null.
   */
  int
  __posix_pthread_attr_getschedpolicy (const __posix_pthread_attr_t* attr,
                                       int* policy)
  {
    if (attr == nullptr || policy == nullptr)
      {
        return EINVAL;
      }

    *policy = attr->schedpolicy;
    return 0;
  }

  /**
   * @brief Set the scheduling policy of a thread attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] policy The new policy.
   * @retval 0 The value was set.
   * @retval EINVAL The pointer is null.
   * @retval ENOTSUP The policy is not supported.
   *
   * @details
   * `SCHED_RR` shares the priority in time slices, and `SCHED_OTHER` is the
   * same. The threads of `SCHED_FIFO` have no time slices.
   */
  int
  __posix_pthread_attr_setschedpolicy (__posix_pthread_attr_t* attr,
                                       int policy)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }
    if (policy != __POSIX_SCHED_OTHER && policy != __POSIX_SCHED_FIFO
        && policy != __POSIX_SCHED_RR)
      {
        return ENOTSUP;
      }

    attr->schedpolicy = policy;
    return 0;
  }

  /**
   * @brief Get the inherit scheduling attribute.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] inheritsched Pointer to the result.
   * @retval 0 The value was returned.
   * @retval EINVAL A pointer is null.
   */
  int
  __posix_pthread_attr_getinheritsched (const __posix_pthread_attr_t* attr,
                                        int* inheritsched)
  {
    if (attr == nullptr || inheritsched == nullptr)
      {
        return EINVAL;
      }

    *inheritsched = attr->inheritsched;
    return 0;
  }

  /**
   * @brief Set the inherit scheduling attribute.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] inheritsched The new value.
   * @retval 0 The value was set.
   * @retval EINVAL The pointer is null, or the value is not valid.
   */
  int
  __posix_pthread_attr_setinheritsched (__posix_pthread_attr_t* attr,
                                        int inheritsched)
  {
    if (attr == nullptr
        || (inheritsched != __POSIX_PTHREAD_INHERIT_SCHED
            && inheritsched != __POSIX_PTHREAD_EXPLICIT_SCHED))
      {
        return EINVAL;
      }

    attr->inheritsched = inheritsched;
    return 0;
  }

  /**
   * @brief Get the contention scope of a thread attributes object.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] scope Pointer to the result.
   * @retval 0 The value was returned.
   * @retval EINVAL A pointer is null.
   */
  int
  __posix_pthread_attr_getscope (const __posix_pthread_attr_t* attr,
                                 int* scope)
  {
    if (attr == nullptr || scope == nullptr)
      {
        return EINVAL;
      }

    *scope = attr->scope;
    return 0;
  }

  /**
   * @brief Set the contention scope of a thread attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] scope The new scope.
   * @retval 0 The value was set.
   * @retval EINVAL The pointer is null, or the value is not valid.
   * @retval ENOTSUP The scope `PTHREAD_SCOPE_PROCESS` is not supported.
   */
  int
  __posix_pthread_attr_setscope (__posix_pthread_attr_t* attr, int scope)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    if (scope == __POSIX_PTHREAD_SCOPE_PROCESS)
      {
        return ENOTSUP;
      }

    if (scope != __POSIX_PTHREAD_SCOPE_SYSTEM)
      {
        return EINVAL;
      }

    attr->scope = scope;
    return 0;
  }

  /**
   * @brief Get the stack size of a thread attributes object.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] stacksize Pointer to the result.
   * @retval 0 The value was returned.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * If no size was set, the result is the default stack size of the
   * system.
   */
  int
  __posix_pthread_attr_getstacksize (const __posix_pthread_attr_t* attr,
                                     size_t* stacksize)
  {
    if (attr == nullptr || stacksize == nullptr)
      {
        return EINVAL;
      }

    *stacksize = attr->stacksize != 0 ? static_cast<size_t> (attr->stacksize)
                                      : rtos::thread::stack::default_size ();
    return 0;
  }

  /**
   * @brief Set the stack size of a thread attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] stacksize The new size, in bytes.
   * @retval 0 The value was set.
   * @retval EINVAL The pointer is null, or the size is smaller than the
   *  minimum stack size.
   */
  int
  __posix_pthread_attr_setstacksize (__posix_pthread_attr_t* attr,
                                     size_t stacksize)
  {
    if (attr == nullptr || stacksize < rtos::thread::stack::min_size ())
      {
        return EINVAL;
      }

    attr->stacksize = stacksize;
    return 0;
  }

  /**
   * @brief Get the stack address and size of a thread attributes object.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] stackaddr Pointer to the address.
   * @param [out] stacksize Pointer to the size.
   * @retval 0 The values were returned.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The address is null if the stack is allocated by the system.
   */
  int
  __posix_pthread_attr_getstack (const __posix_pthread_attr_t* attr,
                                 void** stackaddr, size_t* stacksize)
  {
    if (attr == nullptr || stackaddr == nullptr || stacksize == nullptr)
      {
        return EINVAL;
      }

    *stackaddr = attr->stackaddr;
    *stacksize = attr->stacksize != 0 ? static_cast<size_t> (attr->stacksize)
                                      : rtos::thread::stack::default_size ();
    return 0;
  }

  /**
   * @brief Set the stack address and size of a thread attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] stackaddr The lowest address of the stack.
   * @param [in] stacksize The size, in bytes.
   * @retval 0 The values were set.
   * @retval EINVAL A pointer is null, or the size is smaller than the
   *  minimum stack size, also after the address is aligned.
   *
   * @details
   * The stack belongs to the application, which must keep it valid until
   * the thread is joined or, if it is detached, until it terminates. The
   * core aligns the address to the allocation element of the port, and
   * needs at least the minimum size from there.
   */
  int
  __posix_pthread_attr_setstack (__posix_pthread_attr_t* attr, void* stackaddr,
                                 size_t stacksize)
  {
    // What remains of the stack after the alignment, as in the core.
    void* aligned = stackaddr;
    std::size_t space = stacksize;
    if (attr == nullptr || stackaddr == nullptr
        || std::align (sizeof (rtos::thread::stack::allocation_element_t),
                       rtos::thread::stack::min_size (), aligned, space)
               == nullptr)
      {
        return EINVAL;
      }

    attr->stackaddr = stackaddr;
    attr->stacksize = stacksize;
    return 0;
  }

  /**
   * @brief Get the guard size of a thread attributes object.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] guardsize Pointer to the result.
   * @retval 0 The value was returned.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The system has no guard area, so the result is always zero.
   */
  int
  __posix_pthread_attr_getguardsize (const __posix_pthread_attr_t* attr,
                                     size_t* guardsize)
  {
    if (attr == nullptr || guardsize == nullptr)
      {
        return EINVAL;
      }

    *guardsize = 0;
    return 0;
  }

  /**
   * @brief Set the guard size of a thread attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] guardsize The new size, which must be zero.
   * @retval 0 The value was accepted.
   * @retval EINVAL The pointer is null, or the size is not zero.
   *
   * @details
   * The system has no guard area, so only zero is accepted.
   */
  int
  __posix_pthread_attr_setguardsize (__posix_pthread_attr_t* attr,
                                     size_t guardsize)
  {
    if (attr == nullptr || guardsize != 0)
      {
        return EINVAL;
      }

    return 0;
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/pthread-attr-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
