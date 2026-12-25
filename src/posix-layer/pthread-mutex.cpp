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

#include <cmsis-plus/posix-layer/internal.h>
#include <cmsis-plus/posix-layer/pthread.h>
#include <cmsis-plus/posix-layer/time.h>
#include <cmsis-plus/rtos/os.h>

#include <cerrno>
#include <cstdio>
#include <cstdint>
#include <new>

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
using os::posix_layer::get_mutex;

// The storage of the layer must hold the C++ object.
static_assert (sizeof (__posix_pthread_mutex_t::storage)
                   >= sizeof (rtos::mutex),
               "the storage of the mutex is too small");
static_assert (alignof (__posix_pthread_mutex_t) >= alignof (rtos::mutex),
               "the storage of the mutex is not aligned");

// ----------------------------------------------------------------------------

namespace os::posix_layer
{
  /**
   * @brief Get the mutex object of a layer mutex, constructing it if
   *  needed.
   * @param [in,out] m Pointer to the layer mutex.
   * @return A pointer to the mutex object, or `nullptr` if the mutex was
   *  destroyed.
   *
   * @details
   * A mutex initialised with the static initialiser has the state
   * `STATIC`, and is constructed here, in a scheduler critical section, by
   * the first function that uses it. The mutex is not interruptible, as
   * `pthread_mutex_lock()` cannot return `EINTR`.
   */
  rtos::mutex*
  get_mutex (__posix_pthread_mutex_t* m)
  {
    if (m->state == __POSIX_PTHREAD_MUTEX_STATE_STATIC)
      {
        rtos::scheduler::critical_section cs;
        if (m->state == __POSIX_PTHREAD_MUTEX_STATE_STATIC)
          {
            rtos::mutex::attributes attr;
            attr.mx_type = rtos::mutex::type::normal;
            attr.mx_protocol = rtos::mutex::protocol::none;
            attr.mx_interruptible = false;
            new (static_cast<void*> (m->storage)) rtos::mutex (attr);
            m->state = __POSIX_PTHREAD_MUTEX_STATE_READY;
          }
      }

    if (m->state != __POSIX_PTHREAD_MUTEX_STATE_READY)
      {
        return nullptr;
      }

    return static_cast<rtos::mutex*> (static_cast<void*> (m->storage));
  }
} // namespace os::posix_layer

// ----------------------------------------------------------------------------

// The streams of newlib, with the retargetable locks of the core.
#if defined(OS_IS_CROSS_BUILD) && defined(_RETARGETABLE_LOCKING) \
    && !defined(OS_EXCLUDE_LIBC_LOCKS) && !defined(__SINGLE_THREAD__)
#define OS_POSIX_LAYER_HAS_STREAM_LOCKS

namespace
{
  // The lock of a standard stream is created at its first use. `fileno()`
  // uses the stream without any other effect, but it takes the lock, so it
  // must be called only for a stream not yet initialised, which has no
  // flags, and which no thread can have locked.
  void
  initialise_stream (FILE* file)
  {
    if (file->_flags == 0)
      {
        static_cast<void> (fileno (file));
      }
  }
} // namespace

#endif

// ----------------------------------------------------------------------------

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#endif // defined(__clang__)

extern "C"
{
  /**
   * @brief Initialise a mutex.
   * @param [out] mutex Pointer to the mutex.
   * @param [in] attr Pointer to the attributes, or `nullptr` for the
   *  defaults.
   * @retval 0 The mutex was initialised.
   * @retval EINVAL A pointer is null, or the priority ceiling of a
   *  protect mutex is not valid.
   *
   * @details
   * The mutex is constructed in the storage of the layer type, with the
   * type, the protocol, the robustness, and, for the protocol
   * `PTHREAD_PRIO_PROTECT`, the priority ceiling of the attributes. The
   * protocol defaults to
   * `PTHREAD_PRIO_NONE`, as POSIX requires. The mutex is not
   * interruptible.
   */
  int
  __posix_pthread_mutex_init (__posix_pthread_mutex_t* mutex,
                              const __posix_pthread_mutexattr_t* attr)
  {
    if (mutex == nullptr)
      {
        return EINVAL;
      }

    rtos::mutex::attributes a;
    a.mx_type = static_cast<rtos::mutex::type_t> (
        attr != nullptr ? attr->type : __POSIX_PTHREAD_MUTEX_DEFAULT);
    a.mx_protocol = static_cast<rtos::mutex::protocol_t> (
        attr != nullptr ? attr->protocol : __POSIX_PTHREAD_PRIO_NONE);
    a.mx_interruptible = false;
    if (attr != nullptr)
      {
        a.mx_robustness
            = static_cast<rtos::mutex::robustness_t> (attr->robust);
        if (attr->protocol == __POSIX_PTHREAD_PRIO_PROTECT)
          {
            // The constructor asserts the range.
            if (attr->prioceiling < __POSIX_SCHED_PRIORITY_MIN
                || attr->prioceiling > __POSIX_SCHED_PRIORITY_MAX)
              {
                return EINVAL;
              }
            a.mx_priority_ceiling
                = static_cast<rtos::thread::priority_t> (attr->prioceiling);
          }
      }

    new (static_cast<void*> (mutex->storage)) rtos::mutex (a);
    mutex->state = __POSIX_PTHREAD_MUTEX_STATE_READY;
    return 0;
  }

  /**
   * @brief Destroy a mutex.
   * @param [in,out] mutex Pointer to the mutex.
   * @retval 0 The mutex was destroyed.
   * @retval EBUSY The mutex is locked.
   * @retval EINVAL The pointer is null, or the mutex was destroyed.
   *
   * @details
   * A mutex which was never used, and is still in the static state, has
   * nothing to destruct. After the call, the other functions return
   * `EINVAL` for this mutex.
   */
  int
  __posix_pthread_mutex_destroy (__posix_pthread_mutex_t* mutex)
  {
    if (mutex == nullptr)
      {
        return EINVAL;
      }

    if (mutex->state == __POSIX_PTHREAD_MUTEX_STATE_STATIC)
      {
        mutex->state = __POSIX_PTHREAD_MUTEX_STATE_DESTROYED;
        return 0;
      }

    rtos::mutex* m = get_mutex (mutex);
    if (m == nullptr)
      {
        return EINVAL;
      }

    if (m->owner () != nullptr)
      {
        return EBUSY;
      }

    m->~mutex ();
    mutex->state = __POSIX_PTHREAD_MUTEX_STATE_DESTROYED;
    return 0;
  }

  /**
   * @brief Lock a mutex.
   * @param [in,out] mutex Pointer to the mutex.
   * @retval 0 The mutex was locked.
   * @retval EINVAL The pointer is null, or the mutex was destroyed.
   * @retval EDEADLK The mutex is error-checking, and is already owned by
   *  the calling thread.
   * @retval EAGAIN The recursive count is at the maximum.
   * @retval EOWNERDEAD The mutex is robust, and its previous owner
   *  terminated while holding it; the mutex is locked, and the new owner
   *  must call `pthread_mutex_consistent()`.
   * @retval ENOTRECOVERABLE The state protected by the mutex is not
   *  recoverable.
   *
   * @details
   * Blocks until the mutex is available. Cannot be invoked from
   * interrupt handlers.
   */
  int
  __posix_pthread_mutex_lock (__posix_pthread_mutex_t* mutex)
  {
    if (mutex == nullptr)
      {
        return EINVAL;
      }

    rtos::mutex* m = get_mutex (mutex);
    if (m == nullptr)
      {
        return EINVAL;
      }

    return static_cast<int> (m->lock ());
  }

  /**
   * @brief Try to lock a mutex, without blocking.
   * @param [in,out] mutex Pointer to the mutex.
   * @retval 0 The mutex was locked.
   * @retval EBUSY The mutex is locked.
   * @retval EAGAIN The recursive mutex, locked by the calling thread, is at
   *  the limit of its count.
   * @retval EINVAL The pointer is null, or the mutex was destroyed.
   *
   * @details
   * The core reports a busy mutex with `EWOULDBLOCK`, or, for an
   * error-checking mutex locked by the calling thread, with `EDEADLK`; both
   * are translated to `EBUSY`. On the supported C libraries `EWOULDBLOCK`
   * equals `EAGAIN`, so the overflow of a recursive mutex is told apart by
   * its owner.
   */
  int
  __posix_pthread_mutex_trylock (__posix_pthread_mutex_t* mutex)
  {
    if (mutex == nullptr)
      {
        return EINVAL;
      }

    rtos::mutex* m = get_mutex (mutex);
    if (m == nullptr)
      {
        return EINVAL;
      }

    int res = static_cast<int> (m->try_lock ());
    if (res == EWOULDBLOCK && m->type () == rtos::mutex::type::recursive
        && m->owner () == &rtos::this_thread::thread ())
      {
        return EAGAIN;
      }
    return res == EWOULDBLOCK || res == EDEADLK ? EBUSY : res;
  }

  int
  __posix_pthread_mutex_clocklock (__posix_pthread_mutex_t* mutex,
                                   clockid_t clock_id, const timespec* abstime)
  {
    if (mutex == nullptr)
      {
        return EINVAL;
      }

    rtos::mutex* m = get_mutex (mutex);
    if (m == nullptr)
      {
        return EINVAL;
      }

    // POSIX: the deadline is not checked if the mutex can be locked at once.
    int res = static_cast<int> (m->try_lock ());
    // A recursive mutex at its limit returns EAGAIN, which equals
    // EWOULDBLOCK, to its owner, and there is nothing to wait for.
    if (res != EWOULDBLOCK
        || (m->type () == rtos::mutex::type::recursive
            && m->owner () == &rtos::this_thread::thread ()))
      {
        return res;
      }

    uint64_t timestamp;
    res = __posix_timespec_to_timestamp (clock_id, abstime, &timestamp);
    if (res != 0)
      {
        return res;
      }

    return static_cast<int> (
        m->lock_until (static_cast<rtos::clock::timestamp_t> (timestamp),
                       os::posix_layer::clock_of (clock_id)));
  }

  int
  __posix_pthread_mutex_timedlock (__posix_pthread_mutex_t* mutex,
                                   const timespec* abstime)
  {
    return __posix_pthread_mutex_clocklock (
        mutex, __posix_to_clockid (__POSIX_CLOCK_REALTIME), abstime);
  }

  /**
   * @brief Get the priority ceiling of a mutex.
   * @param [in] mutex Pointer to the mutex.
   * @param [out] prioceiling Pointer to the result.
   * @retval 0 The priority ceiling was returned.
   * @retval EINVAL A pointer is null, the mutex was destroyed, or its
   *  protocol is not `PTHREAD_PRIO_PROTECT`.
   *
   * @details
   * The mutex is not locked by the call.
   */
  int
  __posix_pthread_mutex_getprioceiling (const __posix_pthread_mutex_t* mutex,
                                        int* prioceiling)
  {
    if (mutex == nullptr || prioceiling == nullptr)
      {
        return EINVAL;
      }

    rtos::mutex* m = get_mutex (const_cast<__posix_pthread_mutex_t*> (mutex));
    if (m == nullptr || m->protocol () != rtos::mutex::protocol::protect)
      {
        return EINVAL;
      }

    *prioceiling = static_cast<int> (m->prio_ceiling ());
    return 0;
  }

  /**
   * @brief Set the priority ceiling of a mutex.
   * @param [in,out] mutex Pointer to the mutex.
   * @param [in] prioceiling The new priority ceiling.
   * @param [out] old_ceiling Pointer to the previous ceiling, or
   *  `nullptr`.
   * @retval 0 The priority ceiling was set.
   * @retval EINVAL The mutex pointer is null, the mutex was destroyed,
   *  its protocol is not `PTHREAD_PRIO_PROTECT`, or the priority is
   *  outside the range of the thread priorities.
   *
   * @details
   * The core locks the mutex while it changes the ceiling, so the call
   * can block.
   */
  int
  __posix_pthread_mutex_setprioceiling (__posix_pthread_mutex_t* mutex,
                                        int prioceiling, int* old_ceiling)
  {
    if (mutex == nullptr)
      {
        return EINVAL;
      }

    if (prioceiling < __POSIX_SCHED_PRIORITY_MIN
        || prioceiling > __POSIX_SCHED_PRIORITY_MAX)
      {
        return EINVAL;
      }

    rtos::mutex* m = get_mutex (mutex);
    if (m == nullptr || m->protocol () != rtos::mutex::protocol::protect)
      {
        return EINVAL;
      }

    rtos::thread::priority_t old = 0;
    int res = static_cast<int> (m->prio_ceiling (
        static_cast<rtos::thread::priority_t> (prioceiling), &old));
    if (res == 0 && old_ceiling != nullptr)
      {
        *old_ceiling = static_cast<int> (old);
      }
    return res;
  }

  /**
   * @brief Mark the state protected by a robust mutex as consistent.
   * @param [in,out] mutex Pointer to the mutex.
   * @retval 0 The mutex was marked as consistent.
   * @retval EINVAL The pointer is null, the mutex was destroyed, it is
   *  not robust, or it does not protect an inconsistent state.
   *
   * @details
   * To be called by the owner that received `EOWNERDEAD`, before
   * unlocking the mutex; otherwise the mutex becomes unrecoverable.
   */
  int
  __posix_pthread_mutex_consistent (__posix_pthread_mutex_t* mutex)
  {
    if (mutex == nullptr)
      {
        return EINVAL;
      }

    rtos::mutex* m = get_mutex (mutex);
    if (m == nullptr)
      {
        return EINVAL;
      }

    // The core asserts these conditions, POSIX requires `EINVAL`.
    if (m->robustness () != rtos::mutex::robustness::robust
        || m->is_consistent ())
      {
        return EINVAL;
      }

    return static_cast<int> (m->consistent ());
  }

  /**
   * @brief Unlock a mutex.
   * @param [in,out] mutex Pointer to the mutex.
   * @retval 0 The mutex was unlocked.
   * @retval EINVAL The pointer is null, or the mutex was destroyed.
   * @retval EPERM The mutex is not owned by the calling thread.
   *
   * @details
   * The core returns `ENOTRECOVERABLE` for the unlock which makes a robust
   * mutex unrecoverable, which succeeds.
   */
  int
  __posix_pthread_mutex_unlock (__posix_pthread_mutex_t* mutex)
  {
    if (mutex == nullptr)
      {
        return EINVAL;
      }

    rtos::mutex* m = get_mutex (mutex);
    if (m == nullptr)
      {
        return EINVAL;
      }

    int res = static_cast<int> (m->unlock ());
    return res == ENOTRECOVERABLE ? 0 : res;
  }

  /**
   * @brief Lock a stream.
   * @param [in] file The stream.
   *
   * @details
   * The recursive lock of the stream is that which the functions of the C
   * library take, so their calls for this stream wait. Before the
   * scheduler is started, and in handlers, nothing is locked. It is not a
   * cancellation point. Where the streams have no locks, for example on a
   * host, it is **not implemented**, and sets `errno` to `ENOSYS`.
   */
  void
  __posix_flockfile (FILE* file __attribute__ ((unused)))
  {
#if defined(OS_POSIX_LAYER_HAS_STREAM_LOCKS)
    initialise_stream (file);
    __lock_acquire_recursive (file->_lock);
#else
    errno = ENOSYS;
#endif // defined(OS_POSIX_LAYER_HAS_STREAM_LOCKS)
  }

  /**
   * @brief Try to lock a stream.
   * @param [in] file The stream.
   * @return Zero if the stream was locked, otherwise not zero, `EBUSY`, or
   *  `ENOSYS`, also set in `errno`, where the streams have no locks.
   */
  int
  __posix_ftrylockfile (FILE* file __attribute__ ((unused)))
  {
#if defined(OS_POSIX_LAYER_HAS_STREAM_LOCKS)
    initialise_stream (file);
    // The function of the library returns non-zero on success.
    return __lock_try_acquire_recursive (file->_lock) != 0 ? 0 : EBUSY;
#else
    errno = ENOSYS;
    return ENOSYS;
#endif // defined(OS_POSIX_LAYER_HAS_STREAM_LOCKS)
  }

  /**
   * @brief Unlock a stream.
   * @param [in] file The stream.
   *
   * @details
   * A call by a thread which does not have the lock is ignored. Where the
   * streams have no locks, it sets `errno` to `ENOSYS`.
   */
  void
  __posix_funlockfile (FILE* file __attribute__ ((unused)))
  {
#if defined(OS_POSIX_LAYER_HAS_STREAM_LOCKS)
    __lock_release_recursive (file->_lock);
#else
    errno = ENOSYS;
#endif // defined(OS_POSIX_LAYER_HAS_STREAM_LOCKS)
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/pthread-mutex-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
