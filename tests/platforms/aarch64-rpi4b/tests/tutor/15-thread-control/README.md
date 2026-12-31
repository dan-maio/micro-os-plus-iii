# Lesson 15 — Thread control: states, suspend/resume, interrupt, kill, stack, statistics

## 1. Theory

### The states of a thread

A thread is always in one state:

| State | Meaning | How it gets there |
|---|---|---|
| `ready` | could run, waits for a CPU | created; resumed; its wait ended; preempted |
| `running` | runs on a CPU | picked by the scheduler |
| `suspended` | waits for something | a wait (`lock`, `wait`, `receive`, `sleep_for`, `join`), or `this_thread::suspend ()` |
| `terminated` | returned (or called `exit`), not yet cleaned up | its function returned |
| `destroyed` | its stack released, its joiner woken | the idle thread (the "reaper"), or `kill ()` |

A thread reads only its own state as `running`; anybody else sees it
`ready`, `suspended`, … — on one CPU it cannot be running while another
thread looks.

### Suspend and resume

`this_thread::suspend ()` takes the caller off the CPU until another thread —
or an interrupt — calls `resume ()` on it. It is the primitive under every
wait: a semaphore links the thread into its list and suspends it; `post`
unlinks one and resumes it. Used directly, it is a one-to-one wake-up with
no count: a `resume` sent before the `suspend` is lost.

### Interrupting a wait

`th.interrupt ()` sets the thread's *interrupted* flag and resumes it. A
thread waiting anywhere — a semaphore, a mutex, a queue, a sleep — wakes,
sees the flag, and its call returns `EINTR`. The flag **stays set** until
the thread clears it (`this_thread::thread ().interrupt (false)`): it is the
way to ask a thread to stop what it waits for and look around — for
instance, to shut it down cleanly.

### Kill, and why it is the last resort

`th.kill ()` ends a thread from outside, wherever it is: it is unlinked from
whatever it waited on, its stack is released, its state becomes
`destroyed`. Nothing of the thread's own runs: a mutex it held is released
as *owner dead*, a buffer it was filling stays half-filled. Prefer a request
(a flag, `interrupt ()`) that the thread answers by returning.

### Join and the reaper

A thread that returns is `terminated`; the **idle thread** destroys it —
releases its stack — and only then wakes its joiner. So `join ()` needs the
idle thread to run: a thread that keeps its CPU busy below the joiner (a
`hog`) starves the reaper, and the join never returns. Wait for the work
with a semaphore instead, stop the hog, then join.

### The stack and its high-water mark

Every thread's stack is filled with a magic word when the thread is
created. `stack ().available ()` counts, from the bottom, the words still
holding it — the stack never reached; `size () - available ()` is the
**high-water mark**: the deepest the thread ever went. It counts:

- every function frame (locals, saved registers) on the deepest call chain;
- the frame the thread was started from (its first saved context);
- **every interrupt's frame**: on this port an interrupt saves the
  interrupted thread's registers on that thread's own stack, and runs its
  handler there. So every thread's stack must leave room for the deepest
  interrupt, on top of its own deepest call.

### Statistics

With `OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES` and
`OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES`, the scheduler counts, for
every thread, the times it was scheduled and the CPU time it ran (in
`hrclock` cycles): at every switch, the time since the previous switch goes
to the thread that leaves. All threads' CPU times add up to the elapsed
time of every CPU — one CPU: the elapsed time; four: four times it.

## 2. In µOS++

- `th.state ()` — `thread::state::ready`, `running`, `suspended`,
  `terminated`, `destroyed`.
- `this_thread::suspend ()`; `th.resume ()` (ISR-safe).
- `th.interrupt ()`, `th.interrupt (false)`; `th.interrupted ()`; a wait
  returns `EINTR`.
- `th.kill ()` — `result::ok`; not from an ISR.
- `th.join (&ret)` — waits until `destroyed`, gives the function's result.
- `th.stack ().size ()`, `th.stack ().available ()`.
- `th.statistics ().context_switches ()`, `th.statistics ().cpu_cycles ()`;
  `scheduler::statistics::cpu_cycles ()` (all threads);
  `hrclock.input_clock_frequency_hz ()` to turn cycles into time.
- The lesson's images define the two statistics macros
  (`micro-os-plus-iii-aarch64/test/rpi4b/tests.cmake`, `board_test_defines`).
- The kernel: `micro-os-plus-iii/src/rtos/os-thread.cpp` (`kill ()`,
  `internal_suspend_ ()`, `internal_destroy_ ()`), `os-core.cpp`
  (`internal_switch_threads ()`: the statistics, the pick).

## 3. The lesson

**`1cpu/main.cpp`.**

- *Part A, states and the calls.* A `worker` (`above_normal`) notes its own
  state, then five times counts a run and suspends itself; the main thread
  checks it is `suspended` each time and resumes it. Then it waits on a
  semaphore nobody posts: `interrupt ()` — the wait returns `EINTR`, the flag
  is set until the worker clears it. Then it sleeps 100 s: after 5 ticks,
  `interrupt ()` — `EINTR`. Then it waits forever: `kill ()`; a post on the
  semaphore afterwards stays (value 1): the dead thread is no longer on its
  list. A `below_normal` thread just created is `ready`, killed before it
  ran; a `high` one that returns at once is `terminated`, then joined
  (`destroyed`, result 42).
- *Part B, the stack.* Threads of 8 KiB recurse 0, 4, 8 and 16 frames of a
  256-byte array, inside an interrupt critical section (so that no interrupt
  frame lands on the deepest one), and read their high-water mark there. A
  depth whose thread saw a tick between its creation and its section is run
  again. A `shallow` thread, interrupted by 20 ticks, reads its own.
- *Part C, statistics.* A `pulse` (`above_normal`) works 2 ms and sleeps 2
  ticks, 50 times — 100 ms of CPU — above a `hog` (`below_normal`) that
  spins. The main thread waits on a semaphore the pulse posts (not on
  `join`: the hog starves the reaper), stops the hog, joins both.

**`4cpu/main.cpp`** first releases cores 1–3; the worker runs on core 1, the
diggers on cores 1–3, one pulse and one hog on each of cores 1, 2 and 3.
And **part D**: a `spinner` runs busy on core 2; the main thread, on core 0,
kills it.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, *Files in the
build*), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/15-thread-control/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp` (`second_timer::now_us ()`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tests.cmake` (the statistics macros for `tutor-15-*`)
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-thread.cpp`, `os-core.cpp`, `include/cmsis-plus/rtos/os-sched.h`, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- the worker saw itself `running`; it was `suspended` after each of its 5
  pauses and ran again only when resumed; (4 CPUs) on core 1;
- the interrupted wait returned `EINTR` with the flag set, cleared after;
  the interrupted 100 s sleep returned `EINTR` after 5–49 ticks;
- the killed waiter is `destroyed` and a later post stays; the new lower
  thread was `ready`, killed with 0 runs; the returned one `terminated` (4
  CPUs: or already `destroyed` by an idle core), joined `destroyed` with 42;
- the high-water mark grows with the depth, below the size; 4 → 8 and 8 →
  16 frames cost the same per frame, 256 … 320 bytes; the interrupted
  shallow thread used more than 200 bytes above the depth-0 one;
- each pulse used 95 … 110 % of its 100 ms on the board (… 150 % under
  QEMU) and was scheduled at least 50 times; pulse + hog ≥ 90 % of the
  elapsed time; all threads' CPU time = 1x (4x) the elapsed time, ± 3 %;
- (4 CPUs) the spinner was `running` on core 2; `kill ()` returned `ok`, it is
  `destroyed`, and it did not spin again;
- the heap is back to its level; (4 CPUs) cores 1–3 joined.

## 5. Running it

As lesson 01 (see `../01-bring-up/README.md`, *Running it*), with this
lesson's names; from `micro-os-plus-iii/tests`:

```sh
cd micro-os-plus-iii/tests
export PATH=$HOME/.local/xPacks/@xpack-dev-tools/aarch64-none-elf-gcc/15.2.1-1.1.1/.content/bin:$PWD/xpacks/.bin:$PATH
cmake -S . -B build/aarch64-rpi4b-cmake-gcc-debug -G Ninja \
  -D CMAKE_BUILD_TYPE=Debug -D PLATFORM_NAME=aarch64-rpi4b -D ENABLE_HW_TESTS=ON \
  -D CMAKE_TOOLCHAIN_FILE=$PWD/xpacks/@micro-os-plus/build-helper/cmake/toolchains/aarch64-none-elf-gcc.cmake
ninja -C build/aarch64-rpi4b-cmake-gcc-debug \
  tutor-15-thread-control-1cpu-hwd tutor-15-thread-control-1cpu-qemu \
  tutor-15-thread-control-4cpu-hwd tutor-15-thread-control-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-15-thread-control-1cpu
test/boards/rpi4b/qemu.sh tutor-15-thread-control-4cpu
test/boards/rpi4b/hw.sh   tutor-15-thread-control-1cpu 180
test/boards/rpi4b/hw.sh   tutor-15-thread-control-4cpu 180
```

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-23): 18 s and 22 s
on the board. On the board a frame of the recursion costs 272 bytes (its 256
plus 16); a thread starts with 808 bytes used — the context it is started
from — and an interrupt adds 320 bytes (one CPU) or 384 (four) on top of
the interrupted frame. Each pulse used 100.1 ms of CPU for its 100 ms of
work, and was scheduled about 151 times (each wake, and each tick while it
works); all threads' CPU time came to 1.00x and 4.00x the elapsed time. With
four CPUs, `kill ()` stopped the spinner on core 2 in 4 µs. See
[`RESULTS.md`](RESULTS.md).

### What this lesson found

Two kernel bugs, both of the SMP scheduler only; fixed in this workspace,
in the Zig kernel and in the Desktop workspace:

- **CPU time charged across cores.** The scheduler kept one
  `switch_timestamp_` for all CPUs, so a switch charged the leaving thread
  with the time since the last switch of *any* core. With four cores
  switching every tick, the pulses got 14–56 ms of their 100, and all
  threads together 1.00x the elapsed time instead of 4x. Now one timestamp
  per CPU (`os-sched.h`, `os-core.cpp`).
- **`kill ()` of a thread running on another core never returned.** It
  waited, sending that core IPIs, for the thread to leave it; but the
  core's switch re-links a running thread to the ready list and picks it
  again — a busy thread never left. Now `kill ()` marks it suspended, under
  the kernel lock, before the IPI: the switch leaves it off the list
  (`os-thread.cpp`).

And one rule of the kernel, now in the theory above: `join ()` waits for the
idle thread to destroy the thread; the first version joined the pulse while
the hog kept the CPU, and never returned.
