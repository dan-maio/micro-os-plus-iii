/*
 * data/samples.cpp -- see samples.hpp.
 */

#include "data/samples.hpp"

#include <new>

using namespace os::rtos;

namespace capstone::data
{
  static tutor::sample s_static[per_producer];
  static memory_pool* s_pool = nullptr;

  const char*
  source_name (source s)
  {
    switch (s)
      {
      case source::data:
        return "static";
      case source::stack:
        return "stack";
      case source::heap:
        return "new";
      default:
        return "pool";
      }
  }

  tutor::region
  region_of (source s)
  {
    switch (s)
      {
      case source::data:
        return tutor::region::data;
      case source::stack:
        return tutor::region::stack;
      default:
        return tutor::region::heap; // `new`, and the pool's storage
      }
  }

  bool
  pool_create (void)
  {
    // per_producer blocks: the one pool producer takes them all, each round.
    s_pool = new memory_pool ("samples", per_producer, sizeof (tutor::sample));
    return s_pool != nullptr && s_pool->capacity () == per_producer;
  }

  void
  pool_destroy (void)
  {
    delete s_pool;
    s_pool = nullptr;
  }

  std::size_t
  pool_in_use (void)
  {
    return s_pool != nullptr ? s_pool->count () : 0;
  }

  tutor::sample*
  static_samples (void)
  {
    return s_static;
  }

  tutor::sample*
  take (source s)
  {
    if (s == source::heap)
      return new tutor::sample;
    if (s == source::pool)
      {
        void* b = s_pool->try_alloc ();
        return b != nullptr ? new (b) tutor::sample : nullptr;
      }
    return nullptr;
  }

  void
  give_back (source s, tutor::sample* p)
  {
    if (s == source::heap)
      delete p;
    else if (s == source::pool)
      {
        p->~sample ();
        s_pool->free (p);
      }
  }
} // namespace capstone::data
