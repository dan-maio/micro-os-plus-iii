# Lesson 11 — Message queues: a pipeline, priorities, timeouts

## 1. Theory

### Data, not just a signal

A semaphore says "something is ready"; a **message queue** hands over the
thing itself. It is a bounded FIFO of fixed-size messages, with the
synchronisation built in:

- **send** copies a message into the queue, blocking while it is full;
- **receive** copies the oldest message out, blocking while it is empty.

So a producer and a consumer need nothing else between them — no shared
buffer, no indices, no lock: the queue _is_ the bounded buffer of lessons 07
and 09, and the copy means each side owns its own data. The cost is the copy,
so messages are small (an id, a pointer, a handful of fields), never the bulk
data itself.

### A pipeline

Stages connected by queues form a **pipeline**: each stage receives from
the queue before it, does its part, and sends to the queue after it. Each
queue absorbs the difference in speed between its two stages; when the
slowest stage falls behind, the queues before it fill and the faster stages
block on send — back-pressure travels upstream, exactly as far as it must.

### Priorities

Each message carries a **priority**. A receive takes the highest-priority
message in the queue; among equal priorities, the oldest. So an urgent
message sent after a dozen normal ones is taken before them — it
**overtakes** what is still waiting — while messages of one priority keep
their order. (The priority is the message's, not the thread's: it orders the
queue, not the scheduler.)

### Waiting with a limit

`try_send` / `try_receive` never block (`EWOULDBLOCK` on a full / empty
queue); `timed_send` / `timed_receive` wait at most a given time
(`ETIMEDOUT`). The non-blocking send is what an interrupt handler uses: it
cannot wait for room, so it tries, and counts a refusal.

### Several CPUs

With one stage per core the pipeline runs in parallel: every message
crosses a core, and the queues are what makes that safe — the copy in and
out happens under the kernel's lock, and a receiver blocked on another core
is woken by the cross-core interrupt (lesson 04).

## 2. In µOS++

- `message_queue_inclusive<T, N> q { "name" };` — a queue of `N` messages of
  type `T` with its storage inside the object (no heap); `q.send (&m, prio)`,
  `q.receive (&m, &prio)`, `try_send`, `try_receive` (`EWOULDBLOCK`),
  `timed_send (&m, ticks, prio)`, `timed_receive (&m, ticks, &prio)`
  (`ETIMEDOUT`), `length ()`, `capacity ()`, `reset ()`.
- `message_queue q { "name", msgs, msg_size }` — the untyped form, its
  storage on the heap; `send (ptr, nbytes, prio)`, `receive (ptr, nbytes,
&prio)`.
- Priorities: `message_queue::priority_t`, 0 (`default_priority`) to 255;
  higher first, FIFO within one priority. `try_send` may be called from an
  ISR.
- `micro-os-plus-iii/src/rtos/os-mqueue.cpp`.
- **8.1:** `q.receive_until (&m, timestamp, &prio)` and `q.send_until (&m,
timestamp, prio)`, with an absolute deadline.

## 3. The lesson

**`1cpu/main.cpp`.**

- _Part A, a three-stage pipeline._ `source` (`above_normal`) sends the ids
  0 … 199 to `g_q1` (4 messages), every 20th one — ids 19, 39, … 199 — with
  priority 1, the rest with 0. `filter` (`normal`) receives each with its
  priority, computes `generate (seed, id)` and sends `{id, value}` on to
  `g_q2` (8 messages) with the same priority. `sink` (`below_normal`), which
  spends 200 µs on each message, takes them in order of arrival and records
  that order. The queues fill behind the sink, so urgent messages find
  normal ones waiting.
- _Part B, the semantics._ On an 8-message queue with no receiver: send ids
  1, 2, 3 (priority 0), 100 (10), 4 (0), 101 (10), 50 (5), then receive all
  seven. Then, on the empty queue, `try_receive` and `timed_receive (10)`;
  fill it to capacity, then `try_send` and `timed_send (10)`.
- _Part C, from an interrupt._ The second timer (`tutor::second_timer`,
  lesson 03) `try_send`s 20 messages (ids 0 … 19) to a 4-message queue, one
  every 2 ms; a `high` waiter receives them and measures each from its
  interrupt.

**`4cpu/main.cpp`** first releases cores 1–3, then runs one stage per
core — `source` on core 1, `filter` on core 2, `sink` on core 3 — and in
part C the waiter on core 2 while the ISR runs on core 0.

- _Part D, a frame (8.1)._ A message comes every 4 ticks; the main thread takes
  what arrives within 30 with `receive_until (&m, frame_end)` in a loop. The
  loop ends on time although messages keep coming. Then `send_until ()` on a
  full queue.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, _Files in the
build_), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/11-message-queue/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp` (`second_timer`)
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-mqueue.cpp`, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- all 200 ids arrived exactly once; the normal ids in increasing order, the
  urgent ids in increasing order; at least one urgent id was taken before a
  smaller normal id still waiting; the values' sorted checksum equals
  `reference (seed, 0, 200)`; (4 CPUs) each stage ran on its core;
- the seven messages came out as 100 101 50 1 2 3 4; `try_receive` on the
  empty queue and `try_send` on the full one returned `EWOULDBLOCK`;
  `timed_receive (10)` and `timed_send (10)` returned `ETIMEDOUT` after 10
  ticks;
- all 20 messages sent by the ISR were taken, in order, each within 1 ms on
  the board (20 ms under QEMU); (4 CPUs) the ISR on core 0, the waiter on
  core 2;
- the frame ended at 30 ticks with its messages in order (5 to 9 on the board);
  `send_until` on the full queue returned `ETIMEDOUT` at its deadline;
- the heap is back to its level; (4 CPUs) cores 1–3 joined.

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
  tutor-11-message-queue-1cpu-hwd tutor-11-message-queue-1cpu-qemu \
  tutor-11-message-queue-4cpu-hwd tutor-11-message-queue-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-11-message-queue-1cpu
test/boards/rpi4b/qemu.sh tutor-11-message-queue-4cpu
test/boards/rpi4b/hw.sh   tutor-11-message-queue-1cpu 180
test/boards/rpi4b/hw.sh   tutor-11-message-queue-4cpu 180
```

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-23): 13 s and 15 s
on the board. In both, all 10 urgent ids overtook normal ones still waiting,
and the seven messages of part B came out as 100 101 50 1 2 3 4. Every
message from the ISR reached its waiter 2 µs after its interrupt on the same
core, 3 µs across cores. See [`RESULTS.md`](RESULTS.md).
