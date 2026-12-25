/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2016-2026 Liviu Ionescu. All rights reserved.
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

#include <cmsis-plus/rtos/os.h>
#include <cmsis-plus/diag/instrumentation.h>

#include <cstdint>

// ----------------------------------------------------------------------------

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wc++98-compat"
#if (__clang_major__ >= 20)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
#endif // (__clang_major__ >= 20)
#endif

// ----------------------------------------------------------------------------

namespace os
{
  namespace rtos
  {
    // ------------------------------------------------------------------------

#if !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

    namespace
    {
      /**
       * @brief Compute the distance between consecutive messages in the
       * storage of a queue.
       *
       * @param [in] msg_size_bytes The size of a message, in bytes.
       * @return The size of a message, rounded up to a multiple of the
       * size of a pointer.
       *
       * @details
       * Each free message holds the link to the next free message, so
       * all messages must be aligned to a pointer. This is also the
       * size of each message in `compute_allocated_size_bytes()`, so
       * the messages and the index arrays that follow them fit in the
       * computed storage.
       */
      constexpr std::size_t
      message_stride_bytes (std::size_t msg_size_bytes)
      {
        return (msg_size_bytes + (sizeof (void*) - 1)) & ~(sizeof (void*) - 1);
      }

      /**
       * @brief The request of a thread which waits to send or to receive.
       *
       * @details
       * It is on the stack of the waiting thread, and its node points
       * to it, so that the thread which completes the operation finds the
       * message, or the buffer. A sender fills in `send_msg`, `nbytes`, and
       * `mprio`; a receiver fills in `receive_msg`, `nbytes`, and
       * `mprio_out`, and `send()` stores the priority of the message in
       * `mprio`.
       */
#pragma GCC diagnostic push
#if defined(__GNUC__) // Both GCC and Clang, since Clang defines it too.
#pragma GCC diagnostic ignored "-Wpadded"
#endif // defined(__GNUC__)
      struct mq_request
      {
        /**
         * @brief The message of a waiting sender.
         */
        const void* send_msg;

        /**
         * @brief The buffer of a waiting receiver.
         */
        void* receive_msg;

        /**
         * @brief The size of the message, or of the buffer, in bytes.
         */
        std::size_t nbytes;

        /**
         * @brief Where a waiting receiver expects the priority, or nullptr.
         */
        message_queue::priority_t* mprio_out;

        /**
         * @brief The priority of the message.
         */
        message_queue::priority_t mprio;
      };
#pragma GCC diagnostic pop

      /**
       * @brief Send again the message given to a receiver which was killed.
       * @param [in] node The node of the killed receiver.
       * @par Returns
       *  Nothing.
       *
       * @details
       * Called by `thread::kill()`. The message, still in the buffer on the
       * stack of the receiver, is sent with `try_send()`, so it goes after
       * the messages of the same priority; if the queue is full, it is
       * lost.
       */
      void
      release_received (internal::suspended_thread_node& node)
      {
        auto* req = static_cast<mq_request*> (node.granted_data_);
        auto* queue = static_cast<message_queue*> (node.object_);

        // The buffer of the receiver may be larger than the message.
        queue->try_send (req->receive_msg, queue->msg_size (), req->mprio);
      }

      /**
       * @brief Get the request of the first waiting thread.
       * @param [in] list A list of waiting threads, which is not empty.
       * @return The request of the thread at the head of the list.
       *
       * @details
       * Called in a critical section; the node remains in the list.
       */
      mq_request*
      head_request (internal::waiting_threads_list& list)
      {
        auto* node = static_cast<internal::suspended_thread_node*> (
            const_cast<internal::waiting_thread_node*> (list.head ()));
        return static_cast<mq_request*> (node->granted_data_);
      }
    } // namespace

#endif // !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

    // ------------------------------------------------------------------------

    /**
     * @class message_queue::attributes
     *
     * @details
     * Allow to assign a name and custom attributes (like a static
     * address) to the message queue.
     *
     * To simplify access, the member variables are public and do not
     * require accessors or mutators.
     *
     * If the attributes are modified **after** the message_queue creation,
     * the message_queue attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  Inspired by `mq_attr`
     *  from
     * [<mqueue.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/mqueue.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @var void* message_queue::attributes::mq_queue_address
     *
     * @details
     * Set this variable to a user defined memory area large enough
     * to store the message queue. Usually this is a statically
     * allocated array of structures.
     *
     * The messages hold the links of the list of free messages, so the
     * storage is used from the first address aligned to a pointer; with
     * an address not aligned to a pointer, the storage must be larger
     * than the queue, by up to the size of a pointer minus one.
     *
     * The default value is `nullptr`, which means there is no
     * user defined message queue.
     */

    /**
     * @var std::size_t message_queue::attributes::mq_queue_size_bytes
     *
     * @details
     * The message queue size must match exactly the allocated size. It is
     * used for validation; when the message queue is initialised,
     * this size must be large enough to accommodate the desired
     * message queue.
     *
     * If the @ref mq_queue_address is `nullptr`, this variable is not
     * checked, but it is recommended to leave it zero.
     */

    /**
     * @details
     * This variable is used by the default constructor.
     */
    const message_queue::attributes message_queue::initializer;

    // ------------------------------------------------------------------------

    /**
     * @class message_queue_allocated
     *
     * @details
     * POSIX message queues allow threads to exchange data in the form of
     * messages. Messages are transferred to and from a queue using
     * send() and receive(). Each message has an associated priority,
     * and messages are always delivered to the receiving process
     * highest priority first.
     *
     * The storage for the message queue is allocated dynamically,
     * using a standard C++11 allocator. By default, this is the
     * RTOS specific allocator (`os::memory::allocator`).
     *
     * For special cases, the storage can be allocated outside the
     * class and specified via the `mq_queue_address` and
     * `mq_queue_size_bytes` attributes.
     *
     * A representative instance of this template is `message_queue`,
     * which is also used by the C API.
     *
     * @par Example
     *
     * @code{.cpp}
     * // Define the message type.
     * typedef struct {
     *   uint32_t id;
     * } msg_t;
     *
     * // Define the queue size.
     * constexpr uint32_t queue_size = 5;
     *
     * // User defined allocator.
     * template<typename T>
     *   class my_allocator;
     *
     * // The queue storage is allocated dynamically on the heap.
     * message_queue_allocated<my_allocator<void*>> mq { queue_size,
     * sizeof(msg_t) };
     *
     * void
     * consumer(void)
     * {
     *   // Do something
     *   msg_t msg;
     *   for (; some_condition();)
     *     {
     *       mq.receive(&msg, sizeof(msg));
     *       // Process message
     *       if (msg.id == 7)
     *         {
     *           // Something special
     *         }
     *     }
     *   // Do something else.
     * }
     *
     * void
     * producer(void)
     * {
     *   // Do something
     *   msg_t msg;
     *   msg.id = 7;
     *   mq.send(&msg, sizeof(msg));
     *   // Do something else.
     * }
     * @endcode
     *
     * @par POSIX compatibility
     *  Inspired by `mqd_t`
     *  from
     * [<mqueue.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/mqueue.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @class message_queue
     *
     * @details
     * POSIX message queues allow threads to exchange data in the form of
     * messages. Messages are transferred to and from a queue using
     * send() and receive(). Each message has an associated priority,
     * and messages are always delivered to the receiving process
     * highest priority first.
     *
     * The storage for the message queue is allocated dynamically,
     * using the
     * RTOS specific allocator (`os::memory::allocator`).
     *
     * For special cases, the storage can be allocated outside the
     * class and specified via the `mq_queue_address` and
     * `mq_queue_size_bytes` attributes.
     *
     * message_queue is a representative instance of the
     * message_queue_allocated template;
     * it is also used by the C API.
     *
     * @par Example
     *
     * @code{.cpp}
     * // Define the message type.
     * typedef struct {
     *   uint32_t id;
     * } msg_t;
     *
     * // Define the queue size.
     * constexpr uint32_t queue_size = 5;
     *
     * // The queue storage is allocated dynamically on the heap.
     * message_queue mq { queue_size, sizeof(msg_t) };
     *
     * void
     * consumer(void)
     * {
     *   // Do something
     *   msg_t msg;
     *   for (; some_condition();)
     *     {
     *       mq.receive(&msg, sizeof(msg));
     *       // Process message
     *       if (msg.id == 7)
     *         {
     *           // Something special
     *         }
     *     }
     *   // Do something else.
     * }
     *
     * void
     * producer(void)
     * {
     *   // Do something
     *   msg_t msg;
     *   msg.id = 7;
     *   mq.send(&msg, sizeof(msg));
     *   // Do something else.
     * }
     * @endcode
     *
     * @par POSIX compatibility
     *  Inspired by `mqd_t`
     *  from
     * [<mqueue.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/mqueue.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @class message_queue_typed
     *
     * @details
     * If the message is defined as a type (usually an aggregate), it is
     * possible to automate even further the use of message queues,
     * by using the `message_queue_typed` template, which automatically
     * provides message sizes.
     *
     * @par Example
     *
     * @code{.cpp}
     * // Define the message type.
     * typedef struct {
     *   uint32_t id;
     * } msg_t;
     *
     * // Define the queue size.
     * constexpr uint32_t queue_size = 5;
     *
     * // The queue storage is allocated dynamically on the heap.
     * message_queue_typed<msg_t> mq { queue_size };
     *
     * void
     * consumer(void)
     * {
     *   // Do something
     *   msg_t msg;
     *   for (; some_condition();)
     *     {
     *       mq.receive(&msg);
     *       // Process message
     *       if (msg.id == 7)
     *         {
     *           // Something special
     *         }
     *     }
     *   // Do something else.
     * }
     *
     * void
     * producer(void)
     * {
     *   // Do something
     *   msg_t msg;
     *   msg.id = 7;
     *   mq.send(&msg);
     *   // Do something else.
     * }
     * @endcode
     */

    // ------------------------------------------------------------------------
    /**
     * @class message_queue_inclusive
     *
     * @details
     * If the queue size is known at compile time and the queue is used
     * for the entire application life cycle, it might be preferred to allocate
     * the queue storage statically inside the queue instance.
     *
     * For convenience, `message_queue_inclusive` are also typed, so
     * the message size is handled automatically.
     *
     * @par Example
     *
     * @code{.cpp}
     * // Define the message type.
     * typedef struct {
     *   uint32_t id;
     * } msg_t;
     *
     * // Define the queue size.
     * constexpr uint32_t queue_size = 5;
     *
     * // The queue storage is allocated statically inside this instance.
     * message_queue_inclusive<msg_t, queue_size> mq;
     *
     * void
     * consumer(void)
     * {
     *   // Do something
     *   msg_t msg;
     *   for (; some_condition();)
     *     {
     *       mq.receive(&msg);
     *       // Process message
     *       if (msg.id == 7)
     *         {
     *           // Something special
     *         }
     *     }
     *   // Do something else.
     * }
     *
     * void
     * producer(void)
     * {
     *   // Do something
     *   msg_t msg;
     *   msg.id = 7;
     *   mq.send(&msg);
     *   // Do something else.
     * }
     * @endcode
     */

    // ------------------------------------------------------------------------
    /**
     * @cond ignore
     */

    // Protected internal constructor.
    message_queue::message_queue ()
    {
#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s() @%p %s\n", __func__, this, this->name ());
#endif
    }

    message_queue::message_queue (const char* name)
        : object_named_system{ name }
    {
#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s() @%p %s\n", __func__, this, this->name ());
#endif
    }

    /**
     * @endcond
     */

    /**
     * @details
     * This constructor shall initialise a message queue object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the memory pool attributes shall not be affected.
     * Upon successful initialisation, the state of the
     * message queue object shall become initialised.
     *
     * Only the message queue itself may be used for performing
     * synchronisation. It is not allowed to make copies of
     * message queue objects.
     *
     * In cases where default message queue attributes are
     * appropriate, the variable `message_queue::initializer` can be used to
     * initialise message queue.
     * The effect shall be equivalent to creating a message queue
     * object with the simple constructor.
     *
     * If the attributes define a storage area (via `mq_queue_address` and
     * `mq_queue_size_bytes`), that storage is used, otherwise
     * the storage is dynamically allocated using the RTOS specific allocator
     * (`rtos::memory::allocator`).
     *
     * If the _attr_ attributes are modified **after** the message_queue
     * creation, the message_queue attributes shall not be affected.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    message_queue::message_queue (std::size_t msgs, std::size_t msg_size_bytes,
                                  const attributes& attr,
                                  const allocator_type& allocator)
        : message_queue{ nullptr, msgs, msg_size_bytes, attr, allocator }
    {
    }

    /**
     * @details
     * This constructor shall initialise a named message queue object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the memory pool attributes shall not be affected.
     * Upon successful initialisation, the state of the
     * message queue object shall become initialised.
     *
     * Only the message queue itself may be used for performing
     * synchronisation. It is not allowed to make copies of
     * message queue objects.
     *
     * In cases where default message queue attributes are
     * appropriate, the variable `message_queue::initializer` can be used to
     * initialise message queue.
     * The effect shall be equivalent to creating a message queue
     * object with the simple constructor.
     *
     * If the attributes define a storage area (via `mq_queue_address` and
     * `mq_queue_size_bytes`), that storage is used, otherwise
     * the storage is dynamically allocated using the RTOS specific allocator
     * (`rtos::memory::allocator`).
     *
     * If the _attr_ attributes are modified **after** the message_queue
     * creation, the message_queue attributes shall not be affected.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    message_queue::message_queue (const char* name, std::size_t msgs,
                                  std::size_t msg_size_bytes,
                                  const attributes& attr,
                                  const allocator_type& allocator)
        : object_named_system{ name }
    {
      instrumentation::message_queue::create (this, msgs, msg_size_bytes);

#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s() @%p %s %u %u\n", __func__, this, this->name (),
                     msgs, msg_size_bytes);
#endif

      if (attr.mq_queue_address != nullptr)
        {
          // Do not use any allocator at all.
          internal_construct_ (msgs, msg_size_bytes, attr, nullptr, 0);
        }
      else
        {
          allocator_ = &allocator;

          // If no user storage was provided via attributes,
          // allocate it dynamically via the allocator.
          allocated_queue_size_elements_
              = (compute_allocated_size_bytes<
                     typename allocator_type::value_type> (msgs,
                                                           msg_size_bytes)
                 + sizeof (typename allocator_type::value_type) - 1)
                / sizeof (typename allocator_type::value_type);

          allocated_queue_addr_
              = const_cast<allocator_type&> (allocator).allocate (
                  allocated_queue_size_elements_);

          internal_construct_ (
              msgs, msg_size_bytes, attr, allocated_queue_addr_,
              allocated_queue_size_elements_
                  * sizeof (typename allocator_type::value_type));
        }

      instrumentation::message_queue::create_return (this);
    }

    /**
     * @details
     * This destructor shall destroy the message queue object; the object
     * becomes, in effect, uninitialised. An implementation may cause
     * the destructor to set the object to an invalid value.
     *
     * It shall be safe to destroy an initialised message queue object
     * upon which no threads are currently blocked. Attempting to
     * destroy a message queue object upon which other threads are
     * currently blocked results in undefined behaviour.
     *
     * If the storage for the message queue was dynamically allocated,
     * it is deallocated using the same allocator.
     */
    message_queue::~message_queue ()
    {
      instrumentation::message_queue::destroy (this);

#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

#if !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      // There must be no threads waiting for this queue.
      assert (send_list_.empty ());
      assert (receive_list_.empty ());

#endif

      if (allocated_queue_addr_ != nullptr)
        {
          typedef
              typename std::allocator_traits<allocator_type>::pointer pointer;

          static_cast<allocator_type*> (const_cast<void*> (allocator_))
              ->deallocate (reinterpret_cast<pointer> (allocated_queue_addr_),
                            allocated_queue_size_elements_);
        }

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      port::message_queue::destroy (this);

#endif

      instrumentation::message_queue::destroy_return (this);
    }

    /**
     * @cond ignore
     */

    void
    message_queue::internal_construct_ (std::size_t msgs,
                                        std::size_t msg_size_bytes,
                                        const attributes& attr,
                                        void* queue_address,
                                        std::size_t queue_size_bytes)
    {
      // Don't call this from interrupt handlers.
      os_assert_throw (!interrupts::in_handler_mode (), EPERM);

#if !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)
      clock_ = attr.clock != nullptr ? attr.clock : &sysclock;
#endif
      // The size of the messages, as given; the receive functions require a
      // buffer at least this large, as mq_receive() does (#200).
      msg_size_bytes_
          = static_cast<message_queue::msg_size_t> (msg_size_bytes);
      assert (msg_size_bytes_ == msg_size_bytes);
      assert (msg_size_bytes_ > 0);

      // Each message slot starts with the pointer of the free list, which is
      // read and written as a word: the slots are message_stride_bytes()
      // apart, the size rounded up to a multiple of the pointer size, so that
      // every slot is aligned (ARMv6-M, i.e. Cortex-M0/M0+, faults on
      // unaligned word accesses). The storage size
      // (compute_allocated_size_bytes()) and the layout below assume this
      // rounding. The list of free messages does not consume additional
      // memory, since the pointers are stored at the beginning of the slots,
      // which are large enough to hold one.
      assert (message_stride_bytes (msg_size_bytes_) >= sizeof (void*));

      msgs_ = static_cast<message_queue::size_t> (msgs);
      assert (msgs_ == msgs);
      assert (msgs > 0);

      // If the storage is given explicitly, override attributes.
      if (queue_address != nullptr)
        {
          // The attributes should not define any storage in this case.
          assert (attr.mq_queue_address == nullptr);

          queue_addr_ = queue_address;
          queue_size_bytes_ = queue_size_bytes;
        }
      else
        {
          queue_addr_ = attr.mq_queue_address;
          queue_size_bytes_ = attr.mq_queue_size_bytes;
        }

#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s() @%p %s %u %u %p %u\n", __func__, this, name (),
                     msgs_, msg_size_bytes_, queue_addr_, queue_size_bytes_);
#endif

#if !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)
      std::size_t storage_size
          = compute_allocated_size_bytes<void*> (msgs, msg_size_bytes);
#endif
      if (queue_addr_ != nullptr)
        {
          // The queue must be real, and have a non zero size.
          os_assert_throw (queue_size_bytes_ > 0, EINVAL);
#if !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)
          // The free list stores pointers in the storage: it must be aligned
          // as a pointer.
          os_assert_throw ((reinterpret_cast<std::uintptr_t> (queue_addr_)
                            & (sizeof (void*) - 1))
                               == 0,
                           EINVAL);
#endif
#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)
          os_assert_throw (queue_size_bytes_
                               >= (std::size_t)(msgs * msg_size_bytes),
                           EINVAL);
#else
          // The messages hold the links of the list of free messages, so
          // they must be aligned to a pointer, as the blocks of the memory
          // pools; the storage given by the user may not be aligned.
          void* p = queue_addr_;
          std::size_t sz = queue_size_bytes_;
          queue_addr_ = std::align (alignof (void*), storage_size, p, sz);
          // The queue must fit the aligned storage.
          os_assert_throw (queue_addr_ != nullptr, EINVAL);
          queue_size_bytes_ = sz;
#endif
        }

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      count_ = 0;
      port::message_queue::create (this);

#else

      head_ = no_index;

      // The queue storage must have a real address.
      os_assert_throw (queue_addr_ != nullptr, ENOMEM);

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif
      // The array of prev indexes follows immediately after the content
      // array; the size of the content is a multiple of a pointer, so the
      // indexes are aligned.
      index_t* indexes = static_cast<index_t*> (
          static_cast<void*> (static_cast<char*> (queue_addr_)
                              + msgs * message_stride_bytes (msg_size_bytes)));
      prev_array_ = indexes;
      // The array of next indexes follows immediately the prev array.
      next_array_ = indexes + msgs;
      // The array of priorities follows immediately the next array.
      prio_array_
          = static_cast<priority_t*> (static_cast<void*> (indexes + 2 * msgs));
#pragma GCC diagnostic pop

#if !defined(NDEBUG)
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif
      char* p = reinterpret_cast<char*> (
          reinterpret_cast<char*> (const_cast<priority_t*> (prio_array_))
          + msgs * sizeof (priority_t));
#pragma GCC diagnostic pop

      assert (p - static_cast<char*> (queue_addr_)
              <= static_cast<ptrdiff_t> (queue_size_bytes_));
#endif

      internal_init_ ();
#endif
    }

    void
    message_queue::internal_init_ (void)
    {
      count_ = 0;

#if !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      // Construct a linked list of blocks. Store the pointer at
      // the beginning of each block. Each block
      // will hold the address of the next free block,
      // or `nullptr` at the end.
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif
      char* p = static_cast<char*> (queue_addr_);
      for (std::size_t i = 1; i < msgs_; ++i)
        {
          // Compute the address of the next block; all blocks are
          // aligned to a pointer.
          char* pn = p + message_stride_bytes (msg_size_bytes_);

          // Make this block point to the next one.
          *(static_cast<void**> (static_cast<void*> (p))) = pn;
          // Advance pointer
          p = pn;
        }
#pragma GCC diagnostic pop

      // Mark end of list.
      *(static_cast<void**> (static_cast<void*> (p))) = nullptr;

      first_free_ = queue_addr_; // Pointer to first block.

      head_ = no_index;

      // Need not be inside the critical section,
      // the lists are protected by inner `resume_one()`.

      // Wake-up all threads, if any.
      send_list_.resume_all ();
      receive_list_.resume_all ();

#endif /* !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE) */
    }

#if !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

    /*
     * Internal function.
     * Should be called from an interrupts critical section.
     */
    bool
    message_queue::internal_try_send_ (const void* msg, std::size_t nbytes,
                                       priority_t mprio)
    {
      if (!receive_list_.empty ())
        {
          // A thread waits to receive, so the queue is empty; copy the
          // message directly into its buffer.
          mq_request* req = head_request (receive_list_);
          // The buffer of the receiver is not smaller than the messages
          // of the queue, and the message is not larger than them; pad a
          // shorter message with zeros, as in the queue.
          std::memcpy (req->receive_msg, msg, nbytes);
          if (nbytes < msg_size_bytes_)
            {
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif
              std::memset (static_cast<char*> (req->receive_msg) + nbytes,
                           0x00, msg_size_bytes_ - nbytes);
#pragma GCC diagnostic pop
            }
          req->mprio = mprio;
          if (req->mprio_out != nullptr)
            {
              *req->mprio_out = mprio;
            }
          receive_list_.grant_head (req)->resume ();
          return true;
        }

      if (first_free_ == nullptr)
        {
          // No available space to send the message.
          return false;
        }

        // The first step is to remove the free block from the list,
        // so another concurrent call will not get it too.

        // Get the address where the message will be copied.
        // This is the first free memory block.
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif
      char* dest = static_cast<char*> (first_free_);
#pragma GCC diagnostic pop

      // Update to next free, if any (the last one has nullptr).
      first_free_ = *(static_cast<void**> (first_free_));

      // The second step is to copy the message from the user buffer.
      {
        // ----- Enter uncritical section -------------------------------------
        // interrupts::uncritical_section iucs;

        // Copy message from user buffer to queue storage.
        // #pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
        std::memcpy (dest, msg, nbytes);
        if (nbytes < msg_size_bytes_)
          {
            // Fill in the remaining space with 0x00.
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif
            std::memset (dest + nbytes, 0x00, msg_size_bytes_ - nbytes);
#pragma GCC diagnostic pop
          }
        // ----- Exit uncritical section --------------------------------------
      }

      // The third step is to link the buffer to the list.

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif
      // Using the address, compute the index in the array.
      std::size_t msg_ix
          = (static_cast<std::size_t> (dest - static_cast<char*> (queue_addr_))
             / message_stride_bytes (msg_size_bytes_));
      prio_array_[msg_ix] = mprio;

      if (head_ == no_index)
        {
          // No other message in the queue, enlist this one
          // as head, with links to itself.
          head_ = static_cast<index_t> (msg_ix);
          prev_array_[msg_ix] = static_cast<index_t> (msg_ix);
          next_array_[msg_ix] = static_cast<index_t> (msg_ix);
        }
      else
        {
          std::size_t ix;
          // Arrange to insert between head and tail.
          ix = prev_array_[head_];
          // Check if the priority is higher than the head priority.
          if (mprio > prio_array_[head_])
            {
              // Having the highest priority, the new message
              // becomes the new head.
              head_ = static_cast<index_t> (msg_ix);
            }
          else
            {
              // If not higher than the head, try to insert at the tail,
              // but advance up until the same priority is found.
              while ((mprio > prio_array_[ix]))
                {
                  ix = prev_array_[ix];
                }
            }
          prev_array_[msg_ix] = static_cast<index_t> (ix);
          next_array_[msg_ix] = next_array_[ix];

          // Break the chain and insert the new index.
          std::size_t tmp_ix = next_array_[ix];
          next_array_[ix] = static_cast<index_t> (msg_ix);
          prev_array_[tmp_ix] = static_cast<index_t> (msg_ix);
        }
#pragma GCC diagnostic pop

      // One more message added to the queue.
      ++count_;

      return true;
    }

#endif /* !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE) */

#if !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

    /*
     * Internal function.
     * Should be called from an interrupts critical section.
     */
    bool
    message_queue::internal_try_receive_ (void* msg,
                                          [[maybe_unused]] std::size_t nbytes,
                                          priority_t* mprio)
    {
      assert (nbytes >= msg_size_bytes_);

      if (head_ == no_index)
        {
          return false;
        }

        // Compute the message source address.
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif
      char* src = static_cast<char*> (queue_addr_)
                  + head_ * message_stride_bytes (msg_size_bytes_);
      priority_t prio = prio_array_[head_];
#pragma GCC diagnostic pop

#if defined(OS_TRACE_RTOS_MQUEUE_)
      trace::printf ("%s(%p,%u) @%p %s src %p %p\n", __func__, msg, nbytes,
                     this, name (), src, first_free_);
#endif

      // Unlink it from the list, so another concurrent call will
      // not get it too.
      if (count_ > 1)
        {
          // Remove the current element from the list.
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif
          prev_array_[next_array_[head_]] = prev_array_[head_];
          next_array_[prev_array_[head_]] = next_array_[head_];

          // Next becomes the new head.
          head_ = next_array_[head_];
#pragma GCC diagnostic pop
        }
      else
        {
          // If there was only one, the list is empty now.
          head_ = no_index;
        }

      --count_;

      // Copy to destination
      {
        // ----- Enter uncritical section -------------------------------------
        interrupts::uncritical_section iucs;

        // Copy message from queue to user buffer.
        // #pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
        memcpy (msg, src, msg_size_bytes_);
        if (mprio != nullptr)
          {
            *mprio = prio;
          }
        // ----- Exit uncritical section --------------------------------------
      }

      // After the message was copied, the block can be released.

      // Perform a push_front() on the single linked LIFO list,
      // i.e. add the block to the beginning of the list.

      // Link previous list to this block; may be null, but it does
      // not matter.
      *(static_cast<void**> (static_cast<void*> (src))) = first_free_;

      // Now this block is the first one.
      first_free_ = src;

      // If a thread waits to send, the queue was full; send its message
      // into the free block, so that another thread cannot take it.
      if (!send_list_.empty ())
        {
          mq_request* req = head_request (send_list_);
          internal_try_send_ (req->send_msg, req->nbytes, req->mprio);
          send_list_.grant_head (req)->resume ();
        }

      return true;
    }

#endif /* !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE) */

    /**
     * @endcond
     */

    /**
     * @details
     * The `send()` function shall add the message
     * pointed to by the argument
     * _msg_ to the message queue. The _nbytes_ argument specifies the length
     * of the message, in bytes, pointed to by _msg_. The value of _nbytes_
     * shall be less than or equal to the _msg_size_bytes_ parameter of the
     * message queue object, or `send()` shall fail.
     *
     * If the specified message queue is not full, `send()`
     * shall behave
     * as if the message is inserted into the message queue at the
     * position indicated by the _mprio_ argument. A message with a
     * larger numeric value of _mprio_ shall be inserted before messages
     * with lower values of _mprio_. A message shall be inserted after
     * other messages in the queue, if any, with equal _mprio_. The
     * value of _mprio_ shall be less than `message_queue::max_priority`.
     *
     * If the specified message queue is full, `send()`
     * shall block
     * until space becomes available to enqueue the message, or
     * until `send()` is interrupted.
     * If more than one
     * thread is waiting to send when space becomes available
     * in the message queue and the Priority Scheduling option is
     * supported, then the thread of the highest priority that has
     * been waiting the longest shall be unblocked to send its
     * message. Otherwise, it is unspecified which waiting thread
     * is unblocked.
     *
     * The message of the unblocked thread is added to the queue by the
     * `receive()` which made room for it (direct hand-off), so another
     * thread, even with a higher priority, cannot take that room before
     * it; the function returns `result::ok` even if the thread was
     * interrupted before it ran again. If the thread is killed after that,
     * the message remains in the queue.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`mq_send()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/mq_send.html)
     *  with `O_NONBLOCK` not set,
     *  from
     * [<mqueue.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/mqueue.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    message_queue::send (const void* msg, std::size_t nbytes, priority_t mprio)
    {
      instrumentation::message_queue::send (this, nbytes, mprio);

#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s(%p,%d,%d) @%p %s\n", __func__, msg, nbytes, mprio,
                     this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

      os_assert_err (msg != nullptr, EINVAL);
      os_assert_err (nbytes <= msg_size_bytes_, EMSGSIZE);

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      result_t res = port::message_queue::send (this, msg, nbytes, mprio);

      instrumentation::message_queue::send_retval (this, res);
      return res;

#else

      bool sent;
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        sent = internal_try_send_ (msg, nbytes, mprio);
        // ----- Exit critical section ----------------------------------------
      }

      if (sent)
        {
          // internal_try_send_() resumed a waiting receiver. Rescheduling
          // here, after the critical section, lets it run at once.
          scheduler::internal_reschedule ();

          instrumentation::message_queue::send_retval (this, result::ok);
          return result::ok;
        }

      thread& crt_thread = this_thread::thread ();

      // Prepare a list node pointing to the current thread.
      // Do not worry for being on stack, it is temporarily linked to the
      // list and guaranteed to be removed before this function returns.
      internal::suspended_thread_node node{ crt_thread };
      // receive() may send the message on behalf of this thread.
      mq_request req{ msg, nullptr, nbytes, nullptr, mprio };
      node.object_ = this;
      node.granted_data_ = &req;

      for (;;)
        {
          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            sent = internal_try_send_ (msg, nbytes, mprio);
            if (!sent)
              {
                // A pending interrupt() ends the wait before blocking, since
                // an interrupt() which arrived while this thread was not
                // yet suspended could not wake it.
                if (crt_thread.interrupted ())
                  {
                    instrumentation::message_queue::send_retval (this, EINTR);
                    return EINTR;
                  }

                // Add this thread to the message queue send waiting list.
                scheduler::internal_link_node (
                    send_list_, node,
                    OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_MESSAGE_QUEUE_SEND);
                // state::suspended set in above link().
              }
            // ----- Exit critical section ------------------------------------
          }

          // Either wait, or let the receiver resumed by
          // internal_try_send_() run at once.
          scheduler::internal_reschedule ();

          if (sent)
            {
              instrumentation::message_queue::send_retval (this, result::ok);
              return result::ok;
            }

          if (sent)
            {
              instrumentation::message_queue::send_retval (this, result::ok);
              return result::ok;
            }

          // Remove the thread from the message queue send waiting list,
          // if not already removed by receive().
          scheduler::internal_unlink_node (node);

          // receive() sent the message on behalf of this thread, so the operation
          // succeeded, even if the thread was interrupted, or the deadline
          // passed meanwhile.
          if (node.is_granted_)
            {
              instrumentation::message_queue::send_retval (this, result::ok);
              return result::ok;
            }

          // The thread was not resumed by receive(), so there is no wake-up to
          // pass on.
          if (crt_thread.interrupted ())
            {
#if defined(OS_TRACE_RTOS_MQUEUE)
              trace::printf ("%s(%p,%d,%d) EINTR @%p %s\n", __func__, msg,
                             nbytes, mprio, this, name ());
#endif
              instrumentation::message_queue::send_retval (this, EINTR);
              return EINTR;
            }
        }

      /* NOTREACHED */
      // instrumentation::message_queue::send_retval (this, ENOTRECOVERABLE);
      return ENOTRECOVERABLE;

#endif
    }

    /**
     * @details
     * The `try_send()` function shall try to add the message
     * pointed to by the argument
     * _msg_ to the message queue. The _nbytes_ argument specifies the length
     * of the message, in bytes, pointed to by _msg_. The value of _nbytes_
     * shall be less than or equal to the _msg_size_bytes_ parameter of the
     * message queue object, or `try_send()` shall fail.
     *
     * If the message queue is not full, `try_send()`
     * shall behave
     * as if the message is inserted into the message queue at the
     * position indicated by the _mprio_ argument. A message with a
     * larger numeric value of _mprio_ shall be inserted before messages
     * with lower values of _mprio_. A message shall be inserted after
     * other messages in the queue, if any, with equal _mprio_. The
     * value of _mprio_ shall be less than `message_queue::max_priority`.
     *
     * If the message queue is full, the message shall
     * not be queued and `try_send()` shall return an error.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`mq_send()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/mq_send.html)
     *  with `O_NONBLOCK` set,
     *  from
     * [<mqueue.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/mqueue.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *  <br>Differences from the standard:
     *  - for consistency reasons, EWOULDBLOCK is used, instead of EAGAIN
     *
     * @note Can be invoked from Interrupt Service Routines.
     */
    result_t
    message_queue::try_send (const void* msg, std::size_t nbytes,
                             priority_t mprio)
    {
      instrumentation::message_queue::try_send (this, nbytes, mprio);

#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s(%p,%u,%u) @%p %s\n", __func__, msg, nbytes, mprio,
                     this, name ());
#endif

      os_assert_err (msg != nullptr, EINVAL);
      os_assert_err (nbytes <= msg_size_bytes_, EMSGSIZE);

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      result_t res = port::message_queue::try_send (this, msg, nbytes, mprio);

      instrumentation::message_queue::try_send_retval (this, res);
      return res;

#else
      // Don't call this from high priority interrupts.
      assert (port::interrupts::is_priority_valid ());

      bool sent;
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        sent = internal_try_send_ (msg, nbytes, mprio);
        // ----- Exit critical section ----------------------------------------
      }

      if (sent)
        {
          // internal_try_send_() resumed a waiting receiver. Rescheduling
          // here, after the critical section, lets it run at once.
          scheduler::internal_reschedule ();

          instrumentation::message_queue::try_send_retval (this, result::ok);
          return result::ok;
        }

      instrumentation::message_queue::try_send_retval (this, EWOULDBLOCK);
      return EWOULDBLOCK;

#endif
    }

    /**
     * @details
     * The `timed_send()` function shall add the message
     * pointed to by the argument
     * _msg_ to the message queue. The _nbytes_ argument specifies the length
     * of the message, in bytes, pointed to by _msg_. The value of _nbytes_
     * shall be less than or equal to the _msg_size_bytes_ attribute of the
     * message queue object, or `timed_send()` shall fail.
     *
     * If the message queue is not full, `timed_send()` shall behave
     * as if the message is inserted into the message queue at the
     * position indicated by the _mprio_ argument. A message with a
     * larger numeric value of _mprio_ shall be inserted before messages
     * with lower values of _mprio_. A message shall be inserted after
     * other messages in the queue, if any, with equal _mprio_. The
     * value of _mprio_ shall be less than `message_queue::max_priority`.
     *
     * If the message queue is full, the wait for sufficient
     * room in the queue shall be terminated when the specified timeout
     * expires.
     *
     * If `receive()` added the message to the queue on behalf of the
     * thread, or if the operation is possible when the thread runs again,
     * the function succeeds, even if the deadline passed meanwhile. A
     * message added by `receive()` remains in the queue even if the thread
     * was interrupted before it ran again.
     *
     * The timeout shall expire after the number of time units (that
     * is when the value of that clock equals or exceeds (now()+timeout).
     * The resolution of the timeout shall be the resolution of the
     * clock on which it is based.
     *
     * Under no circumstance shall the operation fail with a timeout
     * if there is sufficient room in the queue to add the message
     * immediately.
     *
     * The clock used for timeouts can be specified via the `clock`
     * attribute. By default, the clock derived from the scheduler
     * timer is used, and the durations are expressed in ticks.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`mq_timedsend()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/mq_timedsend.html)
     *  with `O_NONBLOCK` not set,
     *  from
     * [<mqueue.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/mqueue.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *  <br>Differences from the standard:
     *  - the timeout is not expressed as an absolute time point, but
     * as a relative number of timer ticks (by default, the SysTick
     * clock for CMSIS).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @note The timeout is relative, so the name `send_for()` would be more
     * consistent with `clock::sleep_for()` and with ISO C++. `mq_timedsend()`,
     * whose name is similar, has an absolute time.
     */
    result_t
    message_queue::timed_send (const void* msg, std::size_t nbytes,
                               clock::duration_t timeout, priority_t mprio)
    {
      instrumentation::message_queue::timed_send (this, nbytes, timeout,
                                                  mprio);

#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s(%p,%u,%u,%u) @%p %s\n", __func__, msg, nbytes,
                     timeout, mprio, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

      os_assert_err (msg != nullptr, EINVAL);
      os_assert_err (nbytes <= msg_size_bytes_, EMSGSIZE);

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      result_t res = port::message_queue::timed_send (this, msg, nbytes,
                                                      timeout, mprio);

      instrumentation::message_queue::timed_send_retval (this, res);
      return res;

#else

      result_t res = internal_timed_send_ (
          msg, nbytes, *clock_, clock_->steady_now () + timeout, false, mprio);
      instrumentation::message_queue::timed_send_retval (this, res);
      return res;

#endif
    }

    /**
     * @details
     * The deadline is compared with `now()` of the clock of the object.
     * It is the same as `send_until (…, clock)`, with that clock.
     */
    result_t
    message_queue::send_until (const void* msg, std::size_t nbytes,
                               clock::timestamp_t timestamp, priority_t mprio)
    {
      return send_until (msg, nbytes, timestamp, *clock_, mprio);
    }

    /**
     * @details
     * Same as `timed_send()`, but the deadline is an absolute time. A deadline
     * which already passed fails with `ETIMEDOUT` without waiting; the
     * function never fails with a timeout if there is room in the queue.
     * On an adjustable clock, such as `rtclock`, the deadline follows the
     * changes of the offset.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`mq_timedsend()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/mq_timedsend.html).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    message_queue::send_until (const void* msg, std::size_t nbytes,
                               clock::timestamp_t timestamp, clock& clk,
                               priority_t mprio)
    {
      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

      os_assert_err (msg != nullptr, EINVAL);
      os_assert_err (nbytes <= msg_size_bytes_, EMSGSIZE);

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      // The port has only relative waits.
      clock::duration_t timeout = clk.internal_duration_to_ (timestamp);
      result_t res = port::message_queue::timed_send (this, msg, nbytes,
                                                      timeout, mprio);
      return res;

#else

      return internal_timed_send_ (msg, nbytes, clk, timestamp, true, mprio);

#endif
    }

#if !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

    /**
     * @details
     * The common part of `timed_send()` and `send_until()`.
     */
    result_t
    message_queue::internal_timed_send_ (const void* msg, std::size_t nbytes,
                                         clock& clk,
                                         clock::timestamp_t timestamp,
                                         bool is_absolute, priority_t mprio)
    {
      // Extra test before entering the loop, with its inherent weight.
      // Trade size for speed.
      bool sent;
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        sent = internal_try_send_ (msg, nbytes, mprio);
        // ----- Exit critical section ----------------------------------------
      }

      if (sent)
        {
          // internal_try_send_() resumed a waiting receiver. Rescheduling
          // here, after the critical section, lets it run at once.
          scheduler::internal_reschedule ();

          return result::ok;
        }

      thread& crt_thread = this_thread::thread ();

      // Prepare a list node pointing to the current thread.
      // Do not worry for being on stack, it is temporarily linked to the
      // list and guaranteed to be removed before this function returns.
      internal::suspended_thread_node node{ crt_thread };
      // receive() may send the message on behalf of this thread.
      mq_request req{ msg, nullptr, nbytes, nullptr, mprio };
      node.object_ = this;
      node.granted_data_ = &req;

      internal::clock_timestamps_list& clock_list
          = is_absolute ? clk.internal_absolute_list () : clk.steady_list ();

      clock::timestamp_t timeout_timestamp = timestamp;

      // Prepare a timeout node pointing to the current thread.
      internal::timeout_thread_node timeout_node{ timeout_timestamp,
                                                  crt_thread };

      // The deadline passed while the thread waited.
      // A deadline already passed fails without waiting, as POSIX
      // requires; a relative timeout waits at least until the next tick.
      bool is_expired = is_absolute && (clk.now () >= timestamp);

      for (;;)
        {
          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            sent = internal_try_send_ (msg, nbytes, mprio);
            if (!sent)
              {
                // A pending interrupt() ends the wait before blocking, since
                // an interrupt() which arrived while this thread was not
                // yet suspended could not wake it.
                if (crt_thread.interrupted ())
                  {
                    return EINTR;
                  }

                // Still not available after the deadline; there is no wake-up
                // to pass on.
                if (is_expired)
                  {
#if defined(OS_TRACE_RTOS_MQUEUE)
                    trace::printf ("%s(%p,%u,%u,%u) ETIMEDOUT @%p %s\n",
                                   __func__, msg, nbytes, mprio,
                                   timeout_timestamp, this, name ());
#endif
                    return ETIMEDOUT;
                  }

                // Add this thread to the semaphore waiting list,
                // and the clock timeout list.
                scheduler::internal_link_node (
                    send_list_, node, clock_list, timeout_node,
                    OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_MESSAGE_QUEUE_SEND);
                // state::suspended set in above link().
              }
            // ----- Exit critical section ------------------------------------
          }

          // Either wait, or let the receiver resumed by
          // internal_try_send_() run at once.
          scheduler::internal_reschedule ();

          if (sent)
            {
              return result::ok;
            }

          if (sent)
            {
              instrumentation::message_queue::timed_send_retval (this,
                                                                 result::ok);
              return result::ok;
            }

          // Remove the thread from the message queue send waiting list,
          // if not already removed by receive() and from the clock timeout
          // list, if not already removed by the timer.
          scheduler::internal_unlink_node (node, timeout_node);

          // receive() sent the message on behalf of this thread, so the operation
          // succeeded, even if the thread was interrupted, or the deadline
          // passed meanwhile.
          if (node.is_granted_)
            {
              return result::ok;
            }

          // The thread was not resumed by receive(), so there is no wake-up to
          // pass on.
          if (crt_thread.interrupted ())
            {
#if defined(OS_TRACE_RTOS_MQUEUE)
              trace::printf ("%s(%p,%u,%u,%u) EINTR @%p %s\n", __func__, msg,
                             nbytes, mprio, timeout_timestamp, this, name ());
#endif
              return EINTR;
            }

          // The object may be available, even if the thread runs only after
          // the deadline, so try once more.
          is_expired = (is_absolute ? clk.now () : clk.steady_now ())
                       >= timeout_timestamp;
        }

      /* NOTREACHED */
      return ENOTRECOVERABLE;
    }

#endif

    /**
     * @details
     * The `receive()` function shall receive the oldest
     * of the highest
     * priority message(s) from the message queue. If the size of the
     * buffer in bytes, specified by the _nbytes_ argument, is less than
     * the _msg_size_bytes_ attribute of the message queue, the function
     * shall fail and return an error. Otherwise, the selected message
     * shall be removed from the queue and copied to the buffer pointed
     * to by the _msg_ argument.
     *
     * A buffer larger than the message size is accepted: only
     * _msg_size_bytes_ bytes are written, and the rest of the buffer is not
     * modified. A shorter message was padded with zeros when it was sent.
     *
     * If the value of _nbytes_ is greater than
     * `message_queue::max_msg_size`,
     * the result is implementation-defined.
     *
     * If the argument _mprio_ is not nullptr, the priority of the selected
     * message shall be stored in the location referenced by _mprio_.
     *
     * If the message queue is empty, `receive()` shall block
     * until a message is enqueued on the message queue or until
     * `receive()` is interrupted. If more than one thread
     * is waiting to receive a message when a message arrives at
     * an empty queue and the Priority Scheduling option is supported,
     * then the thread of highest priority that has been waiting the
     * longest shall be selected to receive the message. Otherwise,
     * it is unspecified which waiting thread receives the message.
     *
     * The message is copied directly into the buffer of the waiting
     * thread by `send()` (direct hand-off), so another thread, even with a
     * higher priority, cannot take it before it; the function returns
     * `result::ok` even if the thread was interrupted before it ran again.
     * If the thread is killed before it returns, the message is sent
     * again, after the messages of the same priority; if the queue is
     * full by then, the message is lost.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`mq_receive()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/mq_receive.html)
     *  with `O_NONBLOCK` not set,
     *  from
     * [<mqueue.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/mqueue.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    message_queue::receive (void* msg, std::size_t nbytes, priority_t* mprio)
    {
      instrumentation::message_queue::receive (this, nbytes);

#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s(%p,%u) @%p %s\n", __func__, msg, nbytes, this,
                     name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

      os_assert_err (msg != nullptr, EINVAL);
      os_assert_err (nbytes >= msg_size_bytes_, EMSGSIZE);

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      result_t res = port::message_queue::receive (this, msg, nbytes, mprio);

      instrumentation::message_queue::receive_retval (this, res);
      return res;

#else

      // Extra test before entering the loop, with its inherent weight.
      // Trade size for speed.
      bool received;
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        received = internal_try_receive_ (msg, nbytes, mprio);
        // ----- Exit critical section ----------------------------------------
      }

      if (received)
        {
          // internal_try_receive_() resumed a waiting sender. Rescheduling
          // here, after the critical section, lets it run at once.
          scheduler::internal_reschedule ();

          instrumentation::message_queue::receive_retval (this, result::ok);
          return result::ok;
        }

      thread& crt_thread = this_thread::thread ();

      // Prepare a list node pointing to the current thread.
      // Do not worry for being on stack, it is temporarily linked to the
      // list and guaranteed to be removed before this function returns.
      internal::suspended_thread_node node{ crt_thread };
      // send() may copy a message directly into the buffer; if this thread
      // is killed before it returns, the message is sent again.
      mq_request req{ nullptr, msg, nbytes, mprio, 0 };
      node.release_ = release_received;
      node.object_ = this;
      node.granted_data_ = &req;

      for (;;)
        {
          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            received = internal_try_receive_ (msg, nbytes, mprio);
            if (!received)
              {
                // A pending interrupt() ends the wait before blocking, since
                // an interrupt() which arrived while this thread was not
                // yet suspended could not wake it.
                if (crt_thread.interrupted ())
                  {
                    instrumentation::message_queue::receive_retval (this,
                                                                    EINTR);
                    return EINTR;
                  }

                // Add this thread to the message queue receive waiting list.
                scheduler::internal_link_node (
                    receive_list_, node,
                    OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_MESSAGE_QUEUE_RECEIVE);
                // state::suspended set in above link().
              }
            // ----- Exit critical section ------------------------------------
          }

          // Either wait, or let the sender resumed by
          // internal_try_receive_() run at once.
          scheduler::internal_reschedule ();

          if (received)
            {
              instrumentation::message_queue::receive_retval (this,
                                                              result::ok);
              return result::ok;
            }

          if (received)
            {
              instrumentation::message_queue::receive_retval (this,
                                                              result::ok);
              return result::ok;
            }

          // Remove the thread from the message queue receive waiting list,
          // if not already removed by send().
          scheduler::internal_unlink_node (node);

          // send() copied a message into the buffer, so the operation
          // succeeded, even if the thread was interrupted, or the deadline
          // passed meanwhile.
          if (node.is_granted_)
            {
              instrumentation::message_queue::receive_retval (this,
                                                              result::ok);
              return result::ok;
            }

          // The thread was not resumed by send(), so there is no wake-up to
          // pass on.
          if (crt_thread.interrupted ())
            {
#if defined(OS_TRACE_RTOS_MQUEUE)
              trace::printf ("%s(%p,%u) EINTR @%p %s\n", __func__, msg, nbytes,
                             this, name ());
#endif
              instrumentation::message_queue::receive_retval (this, EINTR);
              return EINTR;
            }
        }

      /* NOTREACHED */
      // instrumentation::message_queue::receive_retval (this,
      // ENOTRECOVERABLE);
      return ENOTRECOVERABLE;

#endif
    }

    /**
     * @details
     * The `try_receive()` function shall try to receive the
     * oldest of the highest
     * priority message(s) from the message queue. If the size of the
     * buffer in bytes, specified by the nbytes argument, is less than
     * the _msg_size_bytes_ attribute of the message queue, the function
     * shall fail and return an error. Otherwise, the selected message
     * shall be removed from the queue and copied to the buffer pointed
     * to by the _msg_ argument.
     *
     * A buffer larger than the message size is accepted: only
     * _msg_size_bytes_ bytes are written, and the rest of the buffer is not
     * modified. A shorter message was padded with zeros when it was sent.
     *
     * If the value of _nbytes_ is greater than
     * `message_queue::max_msg_size`,
     * the result is implementation-defined.
     *
     * If the argument _mprio_ is not nullptr, the priority of the selected
     * message shall be stored in the location referenced by _mprio_.
     *
     * If the message queue is empty, no message shall be removed
     * from the queue, and `try_receive()` shall return an error.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`mq_receive()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/mq_receive.html)
     *  with `O_NONBLOCK` set,
     *  from
     * [<mqueue.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/mqueue.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *  <br>Differences from the standard:
     *  - for consistency reasons, EWOULDBLOCK is used, instead of EAGAIN
     *
     * @note Can be invoked from Interrupt Service Routines.
     */
    result_t
    message_queue::try_receive (void* msg, std::size_t nbytes,
                                priority_t* mprio)
    {
      instrumentation::message_queue::try_receive (this, nbytes);

#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s(%p,%u) @%p %s\n", __func__, msg, nbytes, this,
                     name ());
#endif

      os_assert_err (msg != nullptr, EINVAL);
      os_assert_err (nbytes >= msg_size_bytes_, EMSGSIZE);

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      result_t res
          = port::message_queue::try_receive (this, msg, nbytes, mprio);

      instrumentation::message_queue::try_receive_retval (this, res);
      return res;

#else

      // Don't call this from high priority interrupts.
      assert (port::interrupts::is_priority_valid ());

      bool received;
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        received = internal_try_receive_ (msg, nbytes, mprio);
        // ----- Exit critical section ----------------------------------------
      }

      if (received)
        {
          // internal_try_receive_() resumed a waiting sender. Rescheduling
          // here, after the critical section, lets it run at once.
          scheduler::internal_reschedule ();

          instrumentation::message_queue::try_receive_retval (this,
                                                              result::ok);
          return result::ok;
        }

      instrumentation::message_queue::try_receive_retval (this, EWOULDBLOCK);
      return EWOULDBLOCK;

#endif
    }

    /**
     * @details
     * The `timed_receive()` function shall receive the
     * oldest of the highest
     * priority message(s) from the message queue. If the size of the
     * buffer in bytes, specified by the _nbytes_ argument, is less than
     * the _msg_size_bytes_ attribute of the message queue, the function
     * shall fail and return an error. Otherwise, the selected message
     * shall be removed from the queue and copied to the buffer pointed
     * to by the _msg_ argument.
     *
     * A buffer larger than the message size is accepted: only
     * _msg_size_bytes_ bytes are written, and the rest of the buffer is not
     * modified. A shorter message was padded with zeros when it was sent.
     *
     * If the value of _nbytes_ is greater than
     * `message_queue::max_msg_size`,
     * the result is implementation-defined.
     *
     * If the argument _mprio_ is not nullptr, the priority of the selected
     * message shall be stored in the location referenced by _mprio_.
     *
     * If the message queue is empty, `timed_receive()` shall block
     * until a message is enqueued on the message queue or until
     * `timed_receive()` is interrupted. If more than one thread
     * is waiting to receive a message when a message arrives at
     * an empty queue and the Priority Scheduling option is supported,
     * then the thread of highest priority that has been waiting the
     * longest shall be selected to receive the message. Otherwise,
     * it is unspecified which waiting thread receives the message.
     *
     * The `timed_receive()` function shall receive the oldest of
     * the highest priority messages from the message queue as described
     * for the `receive()` function. However, if no message exists on the
     * queue to satisfy the receive, the wait for such a message shall
     * be terminated when the specified timeout expires.
     *
     * If `send()` copied a message into the buffer, or if a message is
     * available when the thread runs again, the function succeeds, even if
     * the deadline passed meanwhile. A message copied by `send()` is kept
     * even if the thread was interrupted before it ran again.
     *
     * The timeout shall expire after the number of time units (that
     * is when the value of that clock equals or exceeds (now()+duration).
     * The resolution of the timeout shall be the resolution of the
     * clock on which it is based.
     *
     * Under no circumstance shall the operation fail with a timeout
     * if a message can be removed from the message queue immediately.
     *
     * The clock used for timeouts can be specified via the `clock`
     * attribute. By default, the clock derived from the scheduler
     * timer is used, and the durations are expressed in ticks.
     *
     * Compatible with POSIX `mq_receive()` with O_NONBLOCK set.
     * https://pubs.opengroup.org/onlinepubs/9799919799/functions/mq_receive.html#
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`mq_timedreceive()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/mq_timedreceive.html)
     *  with `O_NONBLOCK` not set,
     *  from
     * [<mqueue.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/mqueue.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *  <br>Differences from the standard:
     *  - the timeout is not expressed as an absolute time point, but
     * as a relative number of timer ticks (by default, the SysTick
     * clock for CMSIS).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @note The timeout is relative, so the name `receive_for()` would be more
     * consistent with `clock::sleep_for()` and with ISO C++.
     * `mq_timedreceive()`, whose name is similar, has an absolute time.
     */
    result_t
    message_queue::timed_receive (void* msg, std::size_t nbytes,
                                  clock::duration_t timeout, priority_t* mprio)
    {
      instrumentation::message_queue::timed_receive (this, nbytes, timeout);

#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s(%p,%u,%u) @%p %s\n", __func__, msg, nbytes, timeout,
                     this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

      os_assert_err (msg != nullptr, EINVAL);
      os_assert_err (nbytes >= msg_size_bytes_, EMSGSIZE);

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      result_t res = port::message_queue::timed_receive (this, msg, nbytes,
                                                         timeout, mprio);

      instrumentation::message_queue::timed_receive_retval (this, res);
      return res;

#else

      result_t res = internal_timed_receive_ (
          msg, nbytes, *clock_, clock_->steady_now () + timeout, false, mprio);
      instrumentation::message_queue::timed_receive_retval (this, res);
      return res;

#endif
    }

    /**
     * @details
     * The deadline is compared with `now()` of the clock of the object.
     * It is the same as `receive_until (…, clock)`, with that clock.
     */
    result_t
    message_queue::receive_until (void* msg, std::size_t nbytes,
                                  clock::timestamp_t timestamp,
                                  priority_t* mprio)
    {
      return receive_until (msg, nbytes, timestamp, *clock_, mprio);
    }

    /**
     * @details
     * Same as `timed_receive()`, but the deadline is an absolute time. A
     * deadline which already passed fails with `ETIMEDOUT` without waiting;
     * the function never fails with a timeout if a message is available. On
     * an adjustable clock, such as `rtclock`, the deadline follows the
     * changes of the offset.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`mq_timedreceive()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/mq_timedreceive.html).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    message_queue::receive_until (void* msg, std::size_t nbytes,
                                  clock::timestamp_t timestamp, clock& clk,
                                  priority_t* mprio)
    {
      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

      os_assert_err (msg != nullptr, EINVAL);
      os_assert_err (nbytes >= msg_size_bytes_, EMSGSIZE);

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      // The port has only relative waits.
      clock::duration_t timeout = clk.internal_duration_to_ (timestamp);
      result_t res = port::message_queue::timed_receive (this, msg, nbytes,
                                                         timeout, mprio);
      return res;

#else

      return internal_timed_receive_ (msg, nbytes, clk, timestamp, true,
                                      mprio);

#endif
    }

#if !defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

    /**
     * @details
     * The common part of `timed_receive()` and `receive_until()`.
     */
    result_t
    message_queue::internal_timed_receive_ (void* msg, std::size_t nbytes,
                                            clock& clk,
                                            clock::timestamp_t timestamp,
                                            bool is_absolute,
                                            priority_t* mprio)
    {
      // Extra test before entering the loop, with its inherent weight.
      // Trade size for speed.
      bool received;
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        received = internal_try_receive_ (msg, nbytes, mprio);
        // ----- Exit critical section ----------------------------------------
      }

      if (received)
        {
          // internal_try_receive_() resumed a waiting sender. Rescheduling
          // here, after the critical section, lets it run at once.
          scheduler::internal_reschedule ();

          return result::ok;
        }

      thread& crt_thread = this_thread::thread ();

      // Prepare a list node pointing to the current thread.
      // Do not worry for being on stack, it is temporarily linked to the
      // list and guaranteed to be removed before this function returns.
      internal::suspended_thread_node node{ crt_thread };
      // send() may copy a message directly into the buffer; if this thread
      // is killed before it returns, the message is sent again.
      mq_request req{ nullptr, msg, nbytes, mprio, 0 };
      node.release_ = release_received;
      node.object_ = this;
      node.granted_data_ = &req;

      internal::clock_timestamps_list& clock_list
          = is_absolute ? clk.internal_absolute_list () : clk.steady_list ();
      clock::timestamp_t timeout_timestamp = timestamp;

      // Prepare a timeout node pointing to the current thread.
      internal::timeout_thread_node timeout_node{ timeout_timestamp,
                                                  crt_thread };

      // The deadline passed while the thread waited.
      // A deadline already passed fails without waiting, as POSIX
      // requires; a relative timeout waits at least until the next tick.
      bool is_expired = is_absolute && (clk.now () >= timestamp);

      for (;;)
        {
          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            received = internal_try_receive_ (msg, nbytes, mprio);
            if (!received)
              {
                // A pending interrupt() ends the wait before blocking, since
                // an interrupt() which arrived while this thread was not
                // yet suspended could not wake it.
                if (crt_thread.interrupted ())
                  {
                    return EINTR;
                  }

                // Still not available after the deadline; there is no wake-up
                // to pass on.
                if (is_expired)
                  {
#if defined(OS_TRACE_RTOS_MQUEUE)
                    trace::printf ("%s(%p,%u,%u) ETIMEDOUT @%p %s\n", __func__,
                                   msg, nbytes, timeout_timestamp, this,
                                   name ());
#endif
                    return ETIMEDOUT;
                  }

                // Add this thread to the message queue receive waiting list,
                // and the clock timeout list.
                scheduler::internal_link_node (
                    receive_list_, node, clock_list, timeout_node,
                    OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_MESSAGE_QUEUE_RECEIVE);
                // state::suspended set in above link().
              }
            // ----- Exit critical section ------------------------------------
          }

          // Either wait, or let the sender resumed by
          // internal_try_receive_() run at once.
          scheduler::internal_reschedule ();

          if (received)
            {
              return result::ok;
            }

          if (received)
            {
              instrumentation::message_queue::timed_receive_retval (
                  this, result::ok);
              return result::ok;
            }

          // Remove the thread from the semaphore waiting list,
          // if not already removed by send()and from the clock
          // timeout list, if not already removed by the timer.
          scheduler::internal_unlink_node (node, timeout_node);

          // send() copied a message into the buffer, so the operation
          // succeeded, even if the thread was interrupted, or the deadline
          // passed meanwhile.
          if (node.is_granted_)
            {
              return result::ok;
            }

          // The thread was not resumed by send(), so there is no wake-up to
          // pass on.
          if (crt_thread.interrupted ())
            {
#if defined(OS_TRACE_RTOS_MQUEUE)
              trace::printf ("%s(%p,%u,%u) EINTR @%p %s\n", __func__, msg,
                             nbytes, timeout_timestamp, this, name ());
#endif
              return EINTR;
            }

          // The object may be available, even if the thread runs only after
          // the deadline, so try once more.
          is_expired = (is_absolute ? clk.now () : clk.steady_now ())
                       >= timeout_timestamp;
        }

      /* NOTREACHED */
      return ENOTRECOVERABLE;
    }

#endif

    /**
     * @details
     * Clear both send and receive counter and return the queue to the
     * initial state.
     *
     * @par POSIX compatibility
     *  Extension to standard, no POSIX similar functionality identified.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    message_queue::reset (void)
    {
      instrumentation::message_queue::reset (this);

#if defined(OS_TRACE_RTOS_MQUEUE)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

#if defined(OS_USE_RTOS_PORT_MESSAGE_QUEUE)

      result_t res = port::message_queue::reset (this);

      instrumentation::message_queue::reset_retval (this, res);
      return res;

#else

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        internal_init_ ();

        instrumentation::message_queue::reset_retval (this, result::ok);
        return result::ok;
        // ----- Exit critical section ----------------------------------------
      }

#endif
    }

    // ------------------------------------------------------------------------

  } /* namespace rtos */
} /* namespace os */

// ----------------------------------------------------------------------------
