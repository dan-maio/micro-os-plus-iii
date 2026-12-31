# Lesson 12 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-12-memory-1cpu` | PASS | PASS, 18 s |
| `tutor-12-memory-4cpu` | PASS | PASS, 20 s |

Run on 2026-10-23, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's; the verdict lines,
which the log cut where an OpenOCD message interrupted them, are written in
full), with `lifo (const char*)` defined (README, *What this lesson found in
the library*).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| allocations that found the pool empty (of 320) | 20 | 10 | 20 | 9 |
| most blocks in use (of 13) | 13 | 13 | 13 | 13 |
| `first_fit_top` free chunks: 3 blocks / middle freed / all freed | 1 / 2 / 1 | the same | the same | the same |
| `lifo` free chunks while freeing in reverse, at most | 1 | 1 | 1 | 1 |
| `block_pool`: given of 9 asked | 8 | 8 | 8 | 8 |

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 12 memory (1 CPU) ==+
Lesson 12, one CPU: memory pools and memory resources, their statistics.
  .data   00093880 .. 00093da0
  heap    00369000 .. 04369000
  stack   00094818 .. 000a4810 (thread main)
-- part A: 4 workers x 20 rounds x 4 samples from a pool of 13 blocks (32 B each)
  320 allocations, 20 found the pool empty and waited; at most 13 of 13 in use; 0 outside the pool, 0 bad rounds; now 0 in use (pool count 0)
  [ok] 320 samples allocated, filled and checked
  [ok] never more than 13 blocks, all inside the pool
  [ok] the pool ran dry and allocations waited for a free block
  [ok] the pool ends with nothing in use
-- part B: memory resources over static arenas, and their statistics
  first_fit_top, 3 blocks:     allocated  656 B in 3 chunks, free 1392 B in 1 chunks, max  656 B
  first_fit_top, middle freed: allocated  440 B in 2 chunks, free 1608 B in 2 chunks, max  656 B
  first_fit_top, all freed:    allocated    0 B in 0 chunks, free 2048 B in 1 chunks, max  656 B
  [ok] first_fit_top: freeing the middle block leaves a hole (one more free chunk)
  [ok] first_fit_top: all freed, the arena is one free chunk again
  lifo, 4 blocks:              allocated  704 B in 4 chunks, free 1344 B in 1 chunks, max  704 B
  lifo, freed in reverse:      allocated    0 B in 0 chunks, free 2048 B in 1 chunks, max  704 B
  [ok] lifo: freed in reverse order the arena never fragments (one free chunk throughout)
  block_pool, 9 asked of 8:    allocated  256 B in 8 chunks, free    0 B in 0 chunks, max  256 B
  block_pool, all freed:       allocated    0 B in 0 chunks, free  256 B in 8 chunks, max  256 B
  [ok] block_pool: 8 blocks given, the 9th refused (nullptr)
  [ok] block_pool: all back
  out of memory: 500 B with a 600 B reserve held -> ok after 1 handler call; 4096 B -> nullptr after 1 calls
  [ok] the handler freed the reserve and the allocation succeeded
  [ok] an allocation larger than the arena fails (nullptr)
  [ok] the handler's arena back to zero
  memory_pool of 2: two taken, try_alloc nullptr, timed_alloc(10) nullptr after 10 ticks
  [ok] an empty pool: try_alloc nullptr, timed_alloc nullptr after 10 ticks
  [ok] the small pool back to zero
  [ok] heap back to 16640 B (no `new` behind the pools)
RESULT: PASS (samples from a shared pool, never over capacity, all freed; first_fit_top, lifo, block_pool, out-of-memory handler; every resource back to zero; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 12 memory (4 CPU) ==+
Lesson 12, four CPUs: memory pools and memory resources, their statistics.
  .data   000944c0 .. 000949f0
  heap    0036f000 .. 0436f000
  stack   00099870 .. 000a9868 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: 4 workers (cores 0-3) x 20 rounds x 4 samples from a pool of 13 blocks (32 B each)
  320 allocations, 10 found the pool empty and waited; at most 13 of 13 in use; 0 outside the pool, 0 bad rounds; now 0 in use (pool count 0)
  [ok] 320 samples allocated, filled and checked
  [ok] never more than 13 blocks, all inside the pool
  [ok] the pool ran dry and allocations waited for a free block
  [ok] the pool ends with nothing in use
  [ok] the pool shared by four cores (workers on cores 0, 1, 2, 3)
-- part B: memory resources over static arenas, and their statistics
  first_fit_top, 3 blocks:     allocated  656 B in 3 chunks, free 1392 B in 1 chunks, max  656 B
  first_fit_top, middle freed: allocated  440 B in 2 chunks, free 1608 B in 2 chunks, max  656 B
  first_fit_top, all freed:    allocated    0 B in 0 chunks, free 2048 B in 1 chunks, max  656 B
  [ok] first_fit_top: freeing the middle block leaves a hole (one more free chunk)
  [ok] first_fit_top: all freed, the arena is one free chunk again
  lifo, 4 blocks:              allocated  704 B in 4 chunks, free 1344 B in 1 chunks, max  704 B
  lifo, freed in reverse:      allocated    0 B in 0 chunks, free 2048 B in 1 chunks, max  704 B
  [ok] lifo: freed in reverse order the arena never fragments (one free chunk throughout)
  block_pool, 9 asked of 8:    allocated  256 B in 8 chunks, free    0 B in 0 chunks, max  256 B
  block_pool, all freed:       allocated    0 B in 0 chunks, free  256 B in 8 chunks, max  256 B
  [ok] block_pool: 8 blocks given, the 9th refused (nullptr)
  [ok] block_pool: all back
  out of memory: 500 B with a 600 B reserve held -> ok after 1 handler call; 4096 B -> nullptr after 1 calls
  [ok] the handler freed the reserve and the allocation succeeded
  [ok] an allocation larger than the arena fails (nullptr)
  [ok] the handler's arena back to zero
  memory_pool of 2: two taken, try_alloc nullptr, timed_alloc(10) nullptr after 10 ticks
  [ok] an empty pool: try_alloc nullptr, timed_alloc nullptr after 10 ticks
  [ok] the small pool back to zero
  [ok] heap back to 17392 B (no `new` behind the pools)
RESULT: PASS (samples from a pool shared by four cores, never over capacity, all freed; first_fit_top, lifo, block_pool, out-of-memory handler; every resource back to zero; four CPUs)
```
