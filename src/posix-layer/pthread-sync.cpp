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
#include <cstdint>
#include <new>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#pragma clang diagnostic ignored "-Wpadded"
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wpadded"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
// The casts are needed where the types have other sizes (32-bit targets).
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif // defined(__GNUC__) && !defined(__clang__)

// ----------------------------------------------------------------------------

using namespace os;

static_assert (sizeof (__posix_pthread_barrier_t::storage) >= sizeof (void*),
               "the storage of the barrier must hold a pointer");
static_assert (sizeof (__posix_pthread_rwlock_t::storage) >= sizeof (void*),
               "the storage of the read-write lock must hold a pointer");

namespace
{
  /**
   * @brief A thread which waits for a barrier, or for a read-write lock.
   *
   * @details
   * It is on the stack of the thread. A writer is listed during each wait,
   * and a thread at a barrier until it no longer uses it. It is removed by
   * the thread, or, if it is killed, when it is destroyed.
   */
  struct waiter_node
  {
    /** @brief The next node of the list. */
    waiter_node* next;
    /** @brief The object of the barrier, or of the lock. */
    const void* object;
    /** @brief The waiting thread. */
    rtos::thread* thread;
  };

  /** @brief The waiting threads, for all the barriers and locks; protected
   *  by the scheduler lock. */
  waiter_node* waiters = nullptr;

  /**
   * @brief Add a node to the list of the waiting threads.
   * @param [in,out] node Pointer to the node.
   */
  void
  add_waiter (waiter_node* node)
  {
    rtos::scheduler::critical_section cs;
    node->next = waiters;
    waiters = node;
  }

  /**
   * @brief Remove a node from the list of the waiting threads.
   * @param [in] node Pointer to the node.
   *
   * @details
   * A node which is not in the list is ignored.
   */
  void
  remove_waiter (const waiter_node* node)
  {
    rtos::scheduler::critical_section cs;
    for (waiter_node** p = &waiters; *p != nullptr; p = &(*p)->next)
      {
        if (*p == node)
          {
            *p = node->next;
            return;
          }
      }
  }

  /**
   * @brief Tell if a thread of at least a given priority waits for an object.
   * @param [in] object The object of a barrier, or of a lock.
   * @param [in] priority The priority.
   * @return True if there is such a thread.
   *
   * @details
   * The priorities of the threads are those of now, so the inherited ones
   * count.
   */
  bool
  has_waiter (const void* object, rtos::thread::priority_t priority)
  {
    rtos::scheduler::critical_section cs;
    for (waiter_node* n = waiters; n != nullptr; n = n->next)
      {
        if (n->object == object && n->thread->priority () >= priority)
          {
            return true;
          }
      }
    return false;
  }

  /**
   * @brief The object behind a barrier.
   */
  struct barrier_object
  {
    /** @brief Constructor.
     * @param [in] n The number of threads. */
    explicit barrier_object (unsigned int n) : count (n)
    {
    }

    /** @brief The mutex that protects the members. */
    rtos::mutex mutex{ os::posix_layer::uninterruptible_mutex_attributes{} };
    /** @brief Signalled when the barrier opens. */
    rtos::condition_variable condition;
    /** @brief The number of threads that open the barrier. */
    unsigned int count;
    /** @brief The number of threads that wait now. */
    unsigned int waiting = 0;
    /** @brief Incremented each time the barrier opens. */
    unsigned int generation = 0;
  };

  /**
   * @brief A thread which holds a read-write lock for reading.
   *
   * @details
   * An entry with a zero count is free. The entries of a lock are
   * protected by its mutex, and released only when it is destroyed. A
   * thread which ends while it holds the lock keeps it locked, as before.
   */
  struct reader_entry
  {
    /** @brief The next entry of the lock. */
    reader_entry* next = nullptr;
    /** @brief The thread; meaningful only if the count is not zero. */
    const rtos::thread* thread = nullptr;
    /** @brief The number of read locks that the thread holds. */
    unsigned int count = 0;
  };

  /**
   * @brief The object behind a read-write lock.
   */
  struct rwlock_object
  {
    /** @brief The mutex that protects the members. */
    rtos::mutex mutex{ os::posix_layer::uninterruptible_mutex_attributes{} };
    /** @brief Signalled when the lock is released. */
    rtos::condition_variable condition;
    /** @brief The number of read locks which are held. */
    unsigned int readers = 0;
    /** @brief True if a writer holds the lock. */
    bool writer = false;
    /** @brief The first entry of the readers; the only one which is not
     *  allocated, so that a single reader needs no memory. */
    reader_entry first_reader;
  };

  /**
   * @brief Find the entry of a thread which holds a lock for reading.
   * @param [in] o The object of the lock.
   * @param [in] th The thread.
   * @return The entry, or `nullptr` if the thread holds no read lock.
   *
   * @details
   * The caller must hold the mutex of the lock.
   */
  reader_entry*
  find_reader (rwlock_object* o, const rtos::thread* th)
  {
    for (reader_entry* e = &o->first_reader; e != nullptr; e = e->next)
      {
        if (e->count != 0 && e->thread == th)
          {
            return e;
          }
      }
    return nullptr;
  }

  /**
   * @brief Get a free entry for a new reader of a lock.
   * @param [in,out] o The object of the lock.
   * @return The entry, or `nullptr` if there is no memory for it.
   *
   * @details
   * The caller must hold the mutex of the lock.
   */
  reader_entry*
  free_reader (rwlock_object* o)
  {
    for (reader_entry* e = &o->first_reader; e != nullptr; e = e->next)
      {
        if (e->count == 0)
          {
            return e;
          }
      }

    reader_entry* e = os::posix_layer::try_new ([]
      { return new (std::nothrow) reader_entry; });
    if (e != nullptr)
      {
        e->next = o->first_reader.next;
        o->first_reader.next = e;
      }
    return e;
  }

  /**
   * @brief Get the object of a read-write lock, creating it if needed.
   * @param [in,out] rw Pointer to the lock.
   * @param [out] object The object of the lock.
   * @retval 0 The object was stored.
   * @retval EINVAL The lock was destroyed, or not initialised.
   * @retval ENOMEM There is no memory for the object.
   *
   * @details
   * A lock initialised with the static initialiser is constructed by the
   * first function that uses it.
   */
  int
  get_rwlock (__posix_pthread_rwlock_t* rw, rwlock_object*& object)
  {
    if (rw->state == __POSIX_STATE_STATIC)
      {
        rwlock_object* created = os::posix_layer::try_new ([]
          { return new (std::nothrow) rwlock_object; });
        if (created == nullptr)
          {
            return ENOMEM;
          }

        bool lost = false;
        {
          rtos::scheduler::critical_section cs;
          if (rw->state == __POSIX_STATE_STATIC)
            {
              rw->storage[0] = created;
              rw->state = __POSIX_STATE_READY;
            }
          else
            {
              lost = true;
            }
        }
        if (lost)
          {
            delete created;
          }
      }

    if (rw->state != __POSIX_STATE_READY)
      {
        return EINVAL;
      }

    object = static_cast<rwlock_object*> (rw->storage[0]);
    return 0;
  }

  /**
   * @brief Acquire a read-write lock.
   * @param [in] rw Pointer to the lock.
   * @param [in] write True for a writer.
   * @param [in] try_only True to fail instead of waiting.
   * @param [in] timed True if there is a deadline.
   * @param [in] timestamp The deadline, in ticks of `clock`.
   * @param [in] clock The clock of the deadline.
   * @return Zero, `EBUSY`, `ETIMEDOUT`, `EAGAIN`, or another error number.
   *
   * @details
   * A reader waits while a writer holds the lock, or while a writer of
   * higher or equal priority waits for it. A thread which already holds the
   * lock for reading gets it again at once, since it would otherwise
   * deadlock with a waiting writer. A writer waits while any thread holds
   * the lock.
   */
  int
  acquire (__posix_pthread_rwlock_t* rw, bool write, bool try_only, bool timed,
           uint64_t timestamp, rtos::clock& clock)
  {
    if (rw == nullptr)
      {
        return EINVAL;
      }

    rwlock_object* o = nullptr;
    const int error = get_rwlock (rw, o);
    if (error != 0)
      {
        return error;
      }

    rtos::thread* me = &rtos::this_thread::thread ();
    // Before the mutex is locked, since its contenders may raise the
    // priority of the thread which holds it.
    const rtos::thread::priority_t priority = me->priority ();

    posix_layer::interruption_deferrer deferrer;
    o->mutex.lock ();
    reader_entry* held = write ? nullptr : find_reader (o, me);
    for (;;)
      {
        const bool free
            = !o->writer
              && (write ? o->readers == 0
                        : held != nullptr || !has_waiter (o, priority));
        if (free)
          {
            break;
          }

        if (try_only)
          {
            o->mutex.unlock ();
            return EBUSY;
          }

        waiter_node node{ nullptr, o, me };
        if (write)
          {
            add_waiter (&node);
          }

        deferrer.defer ();
        int res = static_cast<int> (
            timed
                ? o->condition.wait_until (
                      o->mutex,
                      static_cast<rtos::clock::timestamp_t> (timestamp), clock)
                : o->condition.wait (o->mutex));

        if (write)
          {
            remove_waiter (&node);
          }

        if (res != 0)
          {
            // Some readers could wait only for this writer.
            if (write)
              {
                o->condition.broadcast ();
              }
            o->mutex.unlock ();
            return res;
          }
      }

    if (write)
      {
        o->writer = true;
      }
    else
      {
        if (held == nullptr)
          {
            held = free_reader (o);
            if (held == nullptr)
              {
                o->mutex.unlock ();
                return EAGAIN;
              }
            held->thread = me;
          }
        held->count++;
        o->readers++;
      }
    o->mutex.unlock ();
    return 0;
  }

  /**
   * @brief Acquire a read-write lock with a deadline.
   * @param [in] rw Pointer to the lock.
   * @param [in] write True for a writer.
   * @param [in] clock_id The clock of the deadline.
   * @param [in] abstime Pointer to the deadline.
   * @return Zero, or an error number.
   */
  int
  acquire_until (__posix_pthread_rwlock_t* rw, bool write, clockid_t clock_id,
                 const timespec* abstime)
  {
    if (abstime == nullptr)
      {
        return EINVAL;
      }

    uint64_t timestamp;
    int res = __posix_timespec_to_timestamp (clock_id, abstime, &timestamp);
    if (res != 0)
      {
        return res;
      }

    return acquire (rw, write, false, true, timestamp,
                    os::posix_layer::clock_of (clock_id));
  }

  /**
   * @brief Delete the object of a read-write lock.
   * @param [in] o The object.
   *
   * @details
   * The allocated entries of the readers are deleted too.
   */
  void
  delete_rwlock (rwlock_object* o)
  {
    for (reader_entry* e = o->first_reader.next; e != nullptr;)
      {
        reader_entry* next = e->next;
        delete e;
        e = next;
      }
    delete o;
  }

  /**
   * @brief Get the object of a barrier.
   * @param [in] b Pointer to the barrier.
   * @return The object, or `nullptr` if the barrier is not initialised.
   */
  barrier_object*
  get_barrier (__posix_pthread_barrier_t* b)
  {
    return b != nullptr && b->state == __POSIX_STATE_READY
               ? static_cast<barrier_object*> (b->storage[0])
               : nullptr;
  }
} // namespace

// ----------------------------------------------------------------------------

namespace os::posix_layer
{
  void
  forget_waiter (const rtos::thread& th)
  {
    rtos::scheduler::critical_section cs;
    for (waiter_node** p = &waiters; *p != nullptr;)
      {
        if ((*p)->thread == &th)
          {
            *p = (*p)->next;
          }
        else
          {
            p = &(*p)->next;
          }
      }
  }
} // namespace os::posix_layer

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
   * @brief Initialise the attributes of a barrier.
   * @param [out] attr Pointer to the attributes.
   * @retval 0 The attributes were initialised.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * The attributes hold only the `pshared` flag, which is always private.
   */
  int
  __posix_pthread_barrierattr_init (__posix_pthread_barrierattr_t* attr)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }
    attr->pshared = __POSIX_PTHREAD_PROCESS_PRIVATE;
    return 0;
  }

  /**
   * @brief Destroy the attributes of a barrier.
   * @param [in,out] attr Pointer to the attributes.
   * @retval 0 The attributes were destroyed.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * Nothing is released.
   */
  int
  __posix_pthread_barrierattr_destroy (__posix_pthread_barrierattr_t* attr)
  {
    return attr == nullptr ? EINVAL : 0;
  }

  /**
   * @brief Get the process-shared attribute of a barrier.
   * @param [in] attr Pointer to the attributes.
   * @param [out] pshared Pointer to the result.
   * @retval 0 The value was stored.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * Always `PTHREAD_PROCESS_PRIVATE`.
   */
  int
  __posix_pthread_barrierattr_getpshared (
      const __posix_pthread_barrierattr_t* attr, int* pshared)
  {
    if (attr == nullptr || pshared == nullptr)
      {
        return EINVAL;
      }
    *pshared = attr->pshared;
    return 0;
  }

  /**
   * @brief Set the process-shared attribute of a barrier.
   * @param [in,out] attr Pointer to the attributes.
   * @param [in] pshared The value.
   * @retval 0 The value was set.
   * @retval EINVAL The pointer is null, or the value is not valid.
   * @retval ENOTSUP `PTHREAD_PROCESS_SHARED` is not supported.
   *
   * @details
   * There are no processes, so only `PTHREAD_PROCESS_PRIVATE` is
   * accepted.
   */
  int
  __posix_pthread_barrierattr_setpshared (__posix_pthread_barrierattr_t* attr,
                                          int pshared)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }
    if (pshared == __POSIX_PTHREAD_PROCESS_SHARED)
      {
        return ENOTSUP;
      }
    if (pshared != __POSIX_PTHREAD_PROCESS_PRIVATE)
      {
        return EINVAL;
      }
    attr->pshared = pshared;
    return 0;
  }

  /**
   * @brief Initialise a barrier.
   * @param [out] barrier Pointer to the barrier.
   * @param [in] attr Pointer to the attributes, or `nullptr`.
   * @param [in] count The number of threads that open the barrier.
   * @retval 0 The barrier was initialised.
   * @retval EINVAL The pointer is null, or the count is zero.
   * @retval ENOMEM There is not enough memory.
   * @retval ENOTSUP The attributes request a shared barrier.
   *
   * @details
   * The object of the barrier is allocated with `new`.
   */
  int
  __posix_pthread_barrier_init (__posix_pthread_barrier_t* barrier,
                                const __posix_pthread_barrierattr_t* attr,
                                unsigned int count)
  {
    if (barrier == nullptr || count == 0)
      {
        return EINVAL;
      }
    if (attr != nullptr && attr->pshared == __POSIX_PTHREAD_PROCESS_SHARED)
      {
        return ENOTSUP;
      }

    barrier_object* o = os::posix_layer::try_new ([&]
      { return new (std::nothrow) barrier_object (count); });
    if (o == nullptr)
      {
        return ENOMEM;
      }

    barrier->storage[0] = o;
    barrier->state = __POSIX_STATE_READY;
    return 0;
  }

  /**
   * @brief Destroy a barrier.
   * @param [in,out] barrier Pointer to the barrier.
   * @retval 0 The barrier was destroyed.
   * @retval EINVAL The barrier is not initialised.
   * @retval EBUSY Threads wait at the barrier.
   *
   * @details
   * If the barrier opened, but some of the released threads have not left
   * the wait yet, for example when the serial thread destroys it at once,
   * the function sleeps until they do. Then the object of the barrier is
   * deleted. Cannot be invoked from interrupt handlers.
   */
  int
  __posix_pthread_barrier_destroy (__posix_pthread_barrier_t* barrier)
  {
    barrier_object* o = get_barrier (barrier);
    if (o == nullptr)
      {
        return EINVAL;
      }

    {
      rtos::scheduler::critical_section cs;
      if (o->waiting != 0)
        {
          return EBUSY;
        }
      barrier->state = __POSIX_STATE_DESTROYED;
    }

    // The released threads may still use the object.
    posix_layer::interruption_deferrer deferrer;
    while (has_waiter (o, rtos::thread::priority::none))
      {
        deferrer.defer ();
        rtos::sysclock.sleep_for (1);
      }

    delete o;
    return 0;
  }

  /**
   * @brief Wait at a barrier.
   * @param [in,out] barrier Pointer to the barrier.
   * @retval 0 The barrier opened.
   * @retval PTHREAD_BARRIER_SERIAL_THREAD The barrier opened; returned
   *  to one thread.
   * @retval EINVAL The barrier is not initialised.
   *
   * @details
   * The last thread to arrive opens the barrier, and gets the serial
   * thread value. The barrier can be used again at once. Cannot be
   * invoked from interrupt handlers.
   */
  int
  __posix_pthread_barrier_wait (__posix_pthread_barrier_t* barrier)
  {
    barrier_object* o = get_barrier (barrier);
    if (o == nullptr)
      {
        return EINVAL;
      }

    posix_layer::interruption_deferrer deferrer;

    // Listed until the thread no longer uses the object, so that
    // pthread_barrier_destroy() can wait for it.
    waiter_node node{ nullptr, o, &rtos::this_thread::thread () };
    add_waiter (&node);

    o->mutex.lock ();
    const unsigned int generation = o->generation;
    if (++o->waiting == o->count)
      {
        o->waiting = 0;
        o->generation++;
        o->condition.broadcast ();
        o->mutex.unlock ();
        remove_waiter (&node);
        return __POSIX_PTHREAD_BARRIER_SERIAL_THREAD;
      }

    while (generation == o->generation)
      {
        deferrer.defer ();
        o->condition.wait (o->mutex);
      }
    o->mutex.unlock ();
    remove_waiter (&node);
    return 0;
  }

  /**
   * @brief Initialise the attributes of a read-write lock.
   * @param [out] attr Pointer to the attributes.
   * @retval 0 The attributes were initialised.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * The attributes hold only the `pshared` flag, which is always private.
   */
  int
  __posix_pthread_rwlockattr_init (__posix_pthread_rwlockattr_t* attr)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }
    attr->pshared = __POSIX_PTHREAD_PROCESS_PRIVATE;
    return 0;
  }

  /**
   * @brief Destroy the attributes of a read-write lock.
   * @param [in,out] attr Pointer to the attributes.
   * @retval 0 The attributes were destroyed.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * Nothing is released.
   */
  int
  __posix_pthread_rwlockattr_destroy (__posix_pthread_rwlockattr_t* attr)
  {
    return attr == nullptr ? EINVAL : 0;
  }

  /**
   * @brief Get the process-shared attribute of a read-write lock.
   * @param [in] attr Pointer to the attributes.
   * @param [out] pshared Pointer to the result.
   * @retval 0 The value was stored.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * Always `PTHREAD_PROCESS_PRIVATE`.
   */
  int
  __posix_pthread_rwlockattr_getpshared (
      const __posix_pthread_rwlockattr_t* attr, int* pshared)
  {
    if (attr == nullptr || pshared == nullptr)
      {
        return EINVAL;
      }
    *pshared = attr->pshared;
    return 0;
  }

  /**
   * @brief Set the process-shared attribute of a read-write lock.
   * @param [in,out] attr Pointer to the attributes.
   * @param [in] pshared The value.
   * @retval 0 The value was set.
   * @retval EINVAL The pointer is null, or the value is not valid.
   * @retval ENOTSUP `PTHREAD_PROCESS_SHARED` is not supported.
   *
   * @details
   * There are no processes, so only `PTHREAD_PROCESS_PRIVATE` is
   * accepted.
   */
  int
  __posix_pthread_rwlockattr_setpshared (__posix_pthread_rwlockattr_t* attr,
                                         int pshared)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }
    if (pshared == __POSIX_PTHREAD_PROCESS_SHARED)
      {
        return ENOTSUP;
      }
    if (pshared != __POSIX_PTHREAD_PROCESS_PRIVATE)
      {
        return EINVAL;
      }
    attr->pshared = pshared;
    return 0;
  }

  /**
   * @brief Initialise a read-write lock.
   * @param [out] rwlock Pointer to the lock.
   * @param [in] attr Pointer to the attributes, or `nullptr`.
   * @retval 0 The lock was initialised.
   * @retval EINVAL The pointer is null.
   * @retval ENOMEM There is not enough memory.
   * @retval ENOTSUP The attributes request a shared lock.
   *
   * @details
   * The object of the lock is allocated with `new`.
   */
  int
  __posix_pthread_rwlock_init (__posix_pthread_rwlock_t* rwlock,
                               const __posix_pthread_rwlockattr_t* attr)
  {
    if (rwlock == nullptr)
      {
        return EINVAL;
      }
    if (attr != nullptr && attr->pshared == __POSIX_PTHREAD_PROCESS_SHARED)
      {
        return ENOTSUP;
      }

    rwlock_object* o = os::posix_layer::try_new ([]
      { return new (std::nothrow) rwlock_object; });
    if (o == nullptr)
      {
        return ENOMEM;
      }

    rwlock->storage[0] = o;
    rwlock->state = __POSIX_STATE_READY;
    return 0;
  }

  /**
   * @brief Destroy a read-write lock.
   * @param [in,out] rwlock Pointer to the lock.
   * @retval 0 The lock was destroyed.
   * @retval EINVAL The lock is not valid.
   * @retval EBUSY The lock is held, or threads wait for it.
   *
   * @details
   * A lock with the static initialiser that was never used is
   * destroyed without releasing anything.
   */
  int
  __posix_pthread_rwlock_destroy (__posix_pthread_rwlock_t* rwlock)
  {
    if (rwlock == nullptr)
      {
        return EINVAL;
      }

    rwlock_object* o;
    {
      rtos::scheduler::critical_section cs;
      if (rwlock->state == __POSIX_STATE_STATIC)
        {
          rwlock->state = __POSIX_STATE_DESTROYED;
          return 0;
        }
      if (rwlock->state != __POSIX_STATE_READY)
        {
          return EINVAL;
        }

      o = static_cast<rwlock_object*> (rwlock->storage[0]);
      if (o->writer || o->readers != 0
          || has_waiter (o, rtos::thread::priority::none))
        {
          return EBUSY;
        }
      rwlock->state = __POSIX_STATE_DESTROYED;
    }

    delete_rwlock (o);
    return 0;
  }

  /**
   * @brief Lock a read-write lock for reading.
   * @param [in,out] rwlock Pointer to the lock.
   * @retval 0 The lock was acquired.
   * @retval EAGAIN There is no memory to record a further reader.
   * @retval EINVAL The lock is not valid.
   * @retval ENOMEM There is no memory for the object of a lock initialised
   *  with the static initialiser.
   *
   * @details
   * Waits while a writer holds the lock, or a writer of higher or equal
   * priority waits for it, unless the calling thread already holds it for
   * reading. Cannot be invoked from interrupt handlers.
   */
  int
  __posix_pthread_rwlock_rdlock (__posix_pthread_rwlock_t* rwlock)
  {
    return acquire (rwlock, false, false, false, 0, rtos::sysclock);
  }

  /**
   * @brief Try to lock a read-write lock for reading.
   * @param [in,out] rwlock Pointer to the lock.
   * @retval 0 The lock was acquired.
   * @retval EBUSY The lock cannot be acquired without waiting.
   * @retval EAGAIN There is no memory to record a further reader.
   * @retval EINVAL The lock is not valid.
   * @retval ENOMEM There is no memory for the object of a lock initialised
   *  with the static initialiser.
   *
   * @details
   * Does not wait.
   */
  int
  __posix_pthread_rwlock_tryrdlock (__posix_pthread_rwlock_t* rwlock)
  {
    return acquire (rwlock, false, true, false, 0, rtos::sysclock);
  }

  /**
   * @brief Lock a read-write lock for reading, with a deadline.
   * @param [in,out] rwlock Pointer to the lock.
   * @param [in] abstime Pointer to the deadline on `CLOCK_REALTIME`.
   * @retval 0 The lock was acquired.
   * @retval ETIMEDOUT The deadline expired.
   * @retval EAGAIN There is no memory to record a further reader.
   * @retval EINVAL The lock or the deadline is not valid.
   * @retval ENOMEM There is no memory for the object of a lock initialised
   *  with the static initialiser.
   *
   * @details
   * The deadline is absolute.
   */
  int
  __posix_pthread_rwlock_timedrdlock (__posix_pthread_rwlock_t* rwlock,
                                      const timespec* abstime)
  {
    return acquire_until (
        rwlock, false, __posix_to_clockid (__POSIX_CLOCK_REALTIME), abstime);
  }

  /**
   * @brief Lock a read-write lock for reading, with a deadline on a
   *  given clock.
   * @param [in,out] rwlock Pointer to the lock.
   * @param [in] clock_id The clock of the deadline.
   * @param [in] abstime Pointer to the deadline.
   * @retval 0 The lock was acquired.
   * @retval ETIMEDOUT The deadline expired.
   * @retval EAGAIN There is no memory to record a further reader.
   * @retval EINVAL The lock, the clock, or the deadline is not valid.
   * @retval ENOMEM There is no memory for the object of a lock initialised
   *  with the static initialiser.
   *
   * @details
   * The deadline is absolute.
   */
  int
  __posix_pthread_rwlock_clockrdlock (__posix_pthread_rwlock_t* rwlock,
                                      clockid_t clock_id,
                                      const timespec* abstime)
  {
    return acquire_until (rwlock, false, clock_id, abstime);
  }

  /**
   * @brief Lock a read-write lock for writing.
   * @param [in,out] rwlock Pointer to the lock.
   * @retval 0 The lock was acquired.
   * @retval EINVAL The lock is not valid.
   * @retval ENOMEM There is no memory for the object of a lock initialised
   *  with the static initialiser.
   *
   * @details
   * Waits while any thread holds the lock. Cannot be invoked from
   * interrupt handlers.
   */
  int
  __posix_pthread_rwlock_wrlock (__posix_pthread_rwlock_t* rwlock)
  {
    return acquire (rwlock, true, false, false, 0, rtos::sysclock);
  }

  /**
   * @brief Try to lock a read-write lock for writing.
   * @param [in,out] rwlock Pointer to the lock.
   * @retval 0 The lock was acquired.
   * @retval EBUSY The lock cannot be acquired without waiting.
   * @retval EINVAL The lock is not valid.
   * @retval ENOMEM There is no memory for the object of a lock initialised
   *  with the static initialiser.
   *
   * @details
   * Does not wait.
   */
  int
  __posix_pthread_rwlock_trywrlock (__posix_pthread_rwlock_t* rwlock)
  {
    return acquire (rwlock, true, true, false, 0, rtos::sysclock);
  }

  /**
   * @brief Lock a read-write lock for writing, with a deadline.
   * @param [in,out] rwlock Pointer to the lock.
   * @param [in] abstime Pointer to the deadline on `CLOCK_REALTIME`.
   * @retval 0 The lock was acquired.
   * @retval ETIMEDOUT The deadline expired.
   * @retval EINVAL The lock or the deadline is not valid.
   * @retval ENOMEM There is no memory for the object of a lock initialised
   *  with the static initialiser.
   *
   * @details
   * The deadline is absolute.
   */
  int
  __posix_pthread_rwlock_timedwrlock (__posix_pthread_rwlock_t* rwlock,
                                      const timespec* abstime)
  {
    return acquire_until (
        rwlock, true, __posix_to_clockid (__POSIX_CLOCK_REALTIME), abstime);
  }

  /**
   * @brief Lock a read-write lock for writing, with a deadline on a
   *  given clock.
   * @param [in,out] rwlock Pointer to the lock.
   * @param [in] clock_id The clock of the deadline.
   * @param [in] abstime Pointer to the deadline.
   * @retval 0 The lock was acquired.
   * @retval ETIMEDOUT The deadline expired.
   * @retval EINVAL The lock, the clock, or the deadline is not valid.
   * @retval ENOMEM There is no memory for the object of a lock initialised
   *  with the static initialiser.
   *
   * @details
   * The deadline is absolute.
   */
  int
  __posix_pthread_rwlock_clockwrlock (__posix_pthread_rwlock_t* rwlock,
                                      clockid_t clock_id,
                                      const timespec* abstime)
  {
    return acquire_until (rwlock, true, clock_id, abstime);
  }

  /**
   * @brief Unlock a read-write lock.
   * @param [in,out] rwlock Pointer to the lock.
   * @retval 0 The lock was released.
   * @retval EINVAL The lock is not valid.
   * @retval EPERM The lock is not held, or it is held for reading, but not
   *  by the calling thread.
   * @retval ENOMEM There is no memory for the object of a lock initialised
   *  with the static initialiser.
   *
   * @details
   * Releases the write lock, or one of the read locks of the calling
   * thread, and wakes up the waiting threads. The owner of a write lock is
   * not checked.
   */
  int
  __posix_pthread_rwlock_unlock (__posix_pthread_rwlock_t* rwlock)
  {
    if (rwlock == nullptr)
      {
        return EINVAL;
      }

    rwlock_object* o = nullptr;
    const int error = get_rwlock (rwlock, o);
    if (error != 0)
      {
        return error;
      }

    o->mutex.lock ();
    if (o->writer)
      {
        o->writer = false;
      }
    else
      {
        reader_entry* held = find_reader (o, &rtos::this_thread::thread ());
        if (held == nullptr)
          {
            o->mutex.unlock ();
            return EPERM;
          }
        held->count--;
        o->readers--;
      }

    o->condition.broadcast ();
    o->mutex.unlock ();
    return 0;
  }

  /**
   * @brief Initialise a spin lock.
   * @param [out] lock Pointer to the lock.
   * @param [in] pshared `PTHREAD_PROCESS_PRIVATE`.
   * @retval 0 The lock was initialised.
   * @retval EINVAL The pointer is null, or the value is not valid.
   * @retval ENOTSUP `PTHREAD_PROCESS_SHARED` is not supported.
   *
   * @details
   * The lock is a flag, tested and set with the interrupts disabled; a
   * thread that finds it set yields the processor until it is released,
   * so it must not be used for long sections.
   */
  int
  __posix_pthread_spin_init (__posix_pthread_spinlock_t* lock, int pshared)
  {
    if (lock == nullptr)
      {
        return EINVAL;
      }
    if (pshared == __POSIX_PTHREAD_PROCESS_SHARED)
      {
        return ENOTSUP;
      }
    if (pshared != __POSIX_PTHREAD_PROCESS_PRIVATE)
      {
        return EINVAL;
      }

    lock->locked = 0;
    lock->state = __POSIX_STATE_READY;
    return 0;
  }

  /**
   * @brief Destroy a spin lock.
   * @param [in,out] lock Pointer to the lock.
   * @retval 0 The lock was destroyed.
   * @retval EINVAL The lock is not initialised.
   * @retval EBUSY The lock is held.
   *
   * @details
   * Nothing is released.
   */
  int
  __posix_pthread_spin_destroy (__posix_pthread_spinlock_t* lock)
  {
    if (lock == nullptr || lock->state != __POSIX_STATE_READY)
      {
        return EINVAL;
      }
    if (lock->locked != 0)
      {
        return EBUSY;
      }

    lock->state = __POSIX_STATE_DESTROYED;
    return 0;
  }

  /**
   * @brief Lock a spin lock.
   * @param [in,out] lock Pointer to the lock.
   * @retval 0 The lock was acquired.
   * @retval EINVAL The lock is not initialised.
   *
   * @details
   * Yields the processor while the lock is held by another thread.
   */
  int
  __posix_pthread_spin_lock (__posix_pthread_spinlock_t* lock)
  {
    if (lock == nullptr || lock->state != __POSIX_STATE_READY)
      {
        return EINVAL;
      }

    for (;;)
      {
        {
          rtos::interrupts::critical_section ics;
          if (lock->locked == 0)
            {
              lock->locked = 1;
              return 0;
            }
        }
        rtos::this_thread::yield ();
      }
  }

  /**
   * @brief Try to lock a spin lock.
   * @param [in,out] lock Pointer to the lock.
   * @retval 0 The lock was acquired.
   * @retval EBUSY The lock is held.
   * @retval EINVAL The lock is not initialised.
   *
   * @details
   * Does not wait.
   */
  int
  __posix_pthread_spin_trylock (__posix_pthread_spinlock_t* lock)
  {
    if (lock == nullptr || lock->state != __POSIX_STATE_READY)
      {
        return EINVAL;
      }

    rtos::interrupts::critical_section ics;
    if (lock->locked != 0)
      {
        return EBUSY;
      }
    lock->locked = 1;
    return 0;
  }

  /**
   * @brief Unlock a spin lock.
   * @param [in,out] lock Pointer to the lock.
   * @retval 0 The lock was released.
   * @retval EINVAL The lock is not initialised.
   *
   * @details
   * The owner is not checked.
   */
  int
  __posix_pthread_spin_unlock (__posix_pthread_spinlock_t* lock)
  {
    if (lock == nullptr || lock->state != __POSIX_STATE_READY)
      {
        return EINVAL;
      }

    rtos::interrupts::critical_section ics;
    lock->locked = 0;
    return 0;
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/pthread-sync-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
