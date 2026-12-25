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
#include <cmsis-plus/rtos/os.h>

#include <cerrno>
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

namespace
{
  /**
   * @brief The entry of the table of keys.
   */
  struct key_entry
  {
    /** @brief True if the key was created, and not deleted. */
    bool used;
    /** @brief The destructor of the values, or `nullptr`. */
    void (*destructor) (void*);
    /** @brief Incremented at each creation and deletion of the key. */
    unsigned int sequence;
  };

  /**
   * @brief The table of keys; protected by the scheduler lock.
   */
  key_entry keys[OS_INTEGER_POSIX_LAYER_KEYS_MAX];

  /**
   * @brief The values of the keys of one thread.
   *
   * @details
   * A value is valid only if its sequence number matches the one of the
   * key, so the values of a deleted key are ignored, even if the key is
   * created again.
   */
  struct block
  {
    /** @brief The values. */
    void* value[OS_INTEGER_POSIX_LAYER_KEYS_MAX];
    /** @brief The sequence numbers of the keys, when the values were set. */
    unsigned int sequence[OS_INTEGER_POSIX_LAYER_KEYS_MAX];
  };

  /**
   * @brief Check a key.
   * @param [in] key The key.
   * @return True if the key was created, and not deleted.
   */
  bool
  is_valid (__posix_pthread_key_t key)
  {
    rtos::scheduler::critical_section cs;
    return key < OS_INTEGER_POSIX_LAYER_KEYS_MAX && keys[key].used;
  }
} // namespace

namespace os::posix_layer
{
  void
  run_key_destructors (void)
  {
    void** slot = thread_data_slot ();
    if (slot == nullptr || *slot == nullptr)
      {
        return;
      }

    block* b = static_cast<block*> (*slot);
    for (int round = 0; round < __POSIX_PTHREAD_DESTRUCTOR_ITERATIONS; ++round)
      {
        bool called = false;
        for (unsigned int k = 0; k < OS_INTEGER_POSIX_LAYER_KEYS_MAX; ++k)
          {
            void* value = nullptr;
            void (*destructor) (void*) = nullptr;
            {
              rtos::scheduler::critical_section cs;
              if (keys[k].used && b->value[k] != nullptr
                  && b->sequence[k] == keys[k].sequence)
                {
                  value = b->value[k];
                  destructor = keys[k].destructor;
                  b->value[k] = nullptr;
                }
            }

            if (value != nullptr && destructor != nullptr)
              {
                destructor (value);
                called = true;
              }
          }

        if (!called)
          {
            break;
          }
      }

    *slot = nullptr;
    delete b;
  }

  void
  release_thread_data (void* data)
  {
    delete static_cast<block*> (data);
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
   * @brief Create a key of the thread-specific data.
   * @param [out] key Pointer to the key.
   * @param [in] destructor The function that destroys a non-null value
   *  when a thread terminates, or `nullptr`.
   * @retval 0 The key was created.
   * @retval EINVAL The pointer is null.
   * @retval EAGAIN The table has no free entry, see
   *  `OS_INTEGER_POSIX_LAYER_KEYS_MAX`.
   *
   * @details
   * The value of the key is `nullptr` in all the threads.
   */
  int
  __posix_pthread_key_create (__posix_pthread_key_t* key,
                              void (*destructor) (void*))
  {
    if (key == nullptr)
      {
        return EINVAL;
      }

    rtos::scheduler::critical_section cs;
    for (unsigned int k = 0; k < OS_INTEGER_POSIX_LAYER_KEYS_MAX; ++k)
      {
        if (!keys[k].used)
          {
            keys[k].used = true;
            keys[k].destructor = destructor;
            keys[k].sequence = keys[k].sequence + 1;
            *key = k;
            return 0;
          }
      }
    return EAGAIN;
  }

  /**
   * @brief Delete a key of the thread-specific data.
   * @param [in] key The key.
   * @retval 0 The key was deleted.
   * @retval EINVAL The key is not valid.
   *
   * @details
   * The destructors are not called, and the values of the key are
   * discarded.
   */
  int
  __posix_pthread_key_delete (__posix_pthread_key_t key)
  {
    rtos::scheduler::critical_section cs;
    if (key >= OS_INTEGER_POSIX_LAYER_KEYS_MAX || !keys[key].used)
      {
        return EINVAL;
      }

    keys[key].used = false;
    keys[key].destructor = nullptr;
    keys[key].sequence = keys[key].sequence + 1;
    return 0;
  }

  /**
   * @brief Get the value of a key in the calling thread.
   * @param [in] key The key.
   * @return The value, or `nullptr` if it was not set, or if the key is
   *  not valid.
   *
   * @details
   * Does not report errors, as required by POSIX.
   */
  void*
  __posix_pthread_getspecific (__posix_pthread_key_t key)
  {
    if (!is_valid (key))
      {
        return nullptr;
      }

    void** slot = os::posix_layer::thread_data_slot ();
    if (slot == nullptr || *slot == nullptr)
      {
        return nullptr;
      }

    block* b = static_cast<block*> (*slot);
    rtos::scheduler::critical_section cs;
    return b->sequence[key] == keys[key].sequence ? b->value[key] : nullptr;
  }

  /**
   * @brief Set the value of a key in the calling thread.
   * @param [in] key The key.
   * @param [in] value The value.
   * @retval 0 The value was set.
   * @retval EINVAL The key is not valid.
   * @retval ENOMEM There is not enough memory for the values of the
   *  thread.
   *
   * @details
   * The memory for the values of the thread is allocated at the first
   * call, and released when the thread terminates, after the
   * destructors.
   */
  int
  __posix_pthread_setspecific (__posix_pthread_key_t key, const void* value)
  {
    if (!is_valid (key))
      {
        return EINVAL;
      }

    void** slot = os::posix_layer::thread_data_slot ();
    if (slot == nullptr)
      {
        return ENOMEM;
      }

    if (*slot == nullptr)
      {
        block* nb = os::posix_layer::try_new ([]
          { return new (std::nothrow) block{}; });
        if (nb == nullptr)
          {
            return ENOMEM;
          }
        *slot = nb;
      }

    block* b = static_cast<block*> (*slot);
    rtos::scheduler::critical_section cs;
    b->value[key] = const_cast<void*> (value);
    b->sequence[key] = keys[key].sequence;
    return 0;
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/pthread-key-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
