# Lesson 12 — Memory: pools and memory resources

## 1. Theory

### Why not just `new`

A general-purpose heap (`new`, `malloc`) can satisfy any size, but at a
price that matters in a real-time system: its time is not bounded (it
searches a free list), it **fragments** (enough free bytes in total, no
single piece large enough), and it can fail at any moment, far from where
the memory was wasted. An RTOS offers allocators with fewer powers and
better guarantees, each for a pattern of use:

- a **memory pool** of fixed-size blocks: allocation and release take
  constant time, there is no fragmentation (every block fits every request),
  and the capacity is known in advance. When the pool is empty, a thread can
  **wait** for a block — the pool is a synchronisation object too;
- a **first-fit, top-down** allocator over an **arena** (a static buffer):
  any size, like the heap, but bounded to its own buffer, so one subsystem
  cannot exhaust another's memory;
- a **LIFO** allocator: the same, but deterministic and fragmentation-free
  when blocks are released in reverse order of allocation — ideal for
  objects created at start-up, or created and destroyed in nested order;
- a **block pool** resource: fixed-size blocks behind the generic
  memory-resource interface, usable as an allocator for containers.

Each resource keeps **statistics** — bytes and chunks allocated, free,
the most ever allocated — so the system can be measured, and a test can
prove that everything was given back.

### Waiting, and deadlock

A pool that makes threads wait brings back a classic hazard. A thread that
holds some blocks while waiting for one more (_hold and wait_), with other
threads doing the same, can end with every block held and every thread
waiting: a **deadlock**. With _n_ threads each needing _k_ blocks at once, a
pool of `n · (k − 1) + 1` blocks is enough to rule it out — at least one
thread can always complete its set and free it. Below that, take all the
blocks at once or none.

### When it runs out

A fixed arena will run out. A resource may be given an **out-of-memory
handler**, called when an allocation fails: it may free something (a cache,
a reserve) and let the allocation be retried, or give up. Without a handler
the allocation simply fails (`nullptr`), and the caller must cope.

### Several CPUs

A pool shared by threads on four cores is allocated from and released to in
parallel; its internal list is protected by the kernel's lock, so no block
is ever given twice. A thread waiting for a block on one core is woken by a
release on another.

## 2. In µOS++

- `memory_pool_inclusive<T, N> pool { "name" };` — `N` blocks of type `T`,
  the storage in the object; `pool.alloc ()` (waits), `try_alloc ()`,
  `timed_alloc (ticks)` (`nullptr` when none / on timeout), `free (p)`,
  `count ()`, `capacity ()`, `empty ()`, `full ()`, `pool ()` (the storage),
  `block_size ()`.
- `os::memory::first_fit_top_inclusive<B> m { "name" };`,
  `os::memory::lifo_inclusive<B>`, `os::memory::block_pool_typed_inclusive<T,
N>` — `allocate (bytes)`, `deallocate (p, bytes)`; the statistics
  `allocated_bytes ()`, `allocated_chunks ()`, `free_bytes ()`,
  `free_chunks ()`, `max_allocated_bytes ()`, `total_bytes ()`;
  `out_of_memory_handler (fn)`.
- `micro-os-plus-iii/src/rtos/os-mempool.cpp`;
  `micro-os-plus-iii/src/memory/first-fit-top.cpp`, `lifo.cpp`,
  `block-pool.cpp`; `micro-os-plus-iii/include/cmsis-plus/memory/`.
- **8.1:** `pool.alloc_until (timestamp)` (`nullptr` at the deadline); and
  `free ()` with a thread waiting hands it the block.

## 3. The lesson

**`1cpu/main.cpp`.**

- _Part A, samples from a pool instead of `new`._ Four `worker`s
  (`normal`), 20 rounds each. Every round takes 4 samples from
  `g_pool`, a `memory_pool_inclusive<sample, 13>` — first `try_alloc ()`,
  and on `nullptr` counts a wait and calls the blocking `alloc ()` — yielding
  after each, so the four interleave; fills them, yields once more while
  holding all four, checks them and frees them. 4 × 4 = 16 blocks are asked
  for at once, 13 = 4 × (4 − 1) + 1 exist: the pool runs dry, yet cannot
  deadlock. A mutex-guarded counter records the most blocks in use at once,
  and every block's address is checked to lie in the pool.
- _Part B, resources and their statistics._ A `first_fit_top` over 2 KB:
  allocate 100, 200, 300 B, free the middle one (a hole: one more free
  chunk), then the others (one free chunk again). A `lifo` over 2 KB:
  allocate four blocks, free them in reverse — the free list never has more
  than one chunk. A `block_pool` of 8 samples: ask for 9. An arena of 1 KB
  with a 600 B reserve held and an out-of-memory handler that frees it: ask
  for 500 B, then for 4 KB. Finally a `memory_pool` of 2: take both, then
  `try_alloc ()` and `timed_alloc (10)`.

**`4cpu/main.cpp`** first releases cores 1–3, then runs the four workers on
cores 0, 1, 2 and 3, sharing the pool.

- _Part C, the hand-off (8.1)._ A pool of one block: a `below_normal` thread
  waits for it, the main thread frees it and at once calls `try_alloc ()`:
  `nullptr`, the waiter has that very block. Then `alloc_until ()` on the empty
  pool, and with a past deadline on a pool that has a block.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, _Files in the
build_), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/12-memory/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp`
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-mempool.cpp`, `micro-os-plus-iii/src/memory/*.cpp`, `micro-os-plus-iii/include/cmsis-plus/memory/*.h`, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- all 320 samples were allocated, filled and checked; never more than 13
  blocks in use, all inside the pool; at least one allocation found the pool
  empty and waited; the pool ends with nothing in use; (4 CPUs) the workers
  ran on cores 0–3;
- `first_fit_top`: freeing the middle block left one more free chunk, and
  freeing all left one free chunk; `lifo`: never more than one free chunk
  while freeing in reverse; `block_pool`: 8 given, the 9th refused;
- the out-of-memory handler freed the reserve once and the 500 B allocation
  succeeded; the 4 KB one failed; that arena back to zero;
- the empty `memory_pool`: `try_alloc ()` and `timed_alloc (10)` returned
  `nullptr`, the latter after 10 ticks;
- the freed block went to the waiter, not to the thread that freed it;
  `alloc_until` gave `nullptr` at the deadline, and a free block even after it;
- the heap is back to its level (no `new` behind any of it); (4 CPUs) cores
  1–3 joined.

## 5. Running it

As lesson 01 (see `../01-bring-up/README.md`, _Running it_), with this
lesson's names; from `micro-os-plus-iii/tests`:

```sh
cd micro-os-plus-iii/tests
export PATH=$HOME/.local/xPacks/@xpack-dev-tools/aarch64-none-elf-gcc/15.2.1-1.1.1/.content/bin:$PWD/xpacks/.bin:$PATH
cmake -S . -B build/aarch64-rpi4b-cmake-gcc-debug -G Ninja \
  -D CMAKE_BUILD_TYPE=Debug -D PLATFORM_NAME=aarch64-rpi4b -D ENABLE_HW_TESTS=ON \
  -D CMAKE_TOOLCHAIN_FILE=$PWD/xpacks/@micro-os-plus/build-helper/cmake/toolchains/aarch64-none-elf-gcc.cmake
ninja -C build/aarch64-rpi4b-cmake-gcc-debug \
  tutor-12-memory-1cpu-hwd tutor-12-memory-1cpu-qemu \
  tutor-12-memory-4cpu-hwd tutor-12-memory-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-12-memory-1cpu
test/boards/rpi4b/qemu.sh tutor-12-memory-4cpu
test/boards/rpi4b/hw.sh   tutor-12-memory-1cpu 180
test/boards/rpi4b/hw.sh   tutor-12-memory-4cpu 180
```

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-23): 18 s and 20 s
on the board. With one CPU, 20 of the 320 allocations found the pool empty
and waited — the same on the board and under QEMU, since the yields fix the
order; with four, 9–10. The statistics show each resource's character: the
hole that first-fit leaves and closes, the single free chunk of the LIFO,
the 9th block refused. See [`RESULTS.md`](RESULTS.md).

### What this lesson found in the library

The first build did not link: `lifo_inclusive<N> (name)` calls the base
constructor `lifo (const char* name)`, which `lifo.h` declared but nobody
defined — `first_fit_top` has its own, inline. No code had used
`lifo_inclusive` before. The constructor is now defined inline in
`lifo.h`, like `first_fit_top`'s.

The first run hung: with 6 samples per round from 16 blocks, four workers
each holding 4 waited for ever — the hold-and-wait deadlock of section 1,
in the lesson's own design. It now uses 4 per round and the
`n · (k − 1) + 1` pool.
