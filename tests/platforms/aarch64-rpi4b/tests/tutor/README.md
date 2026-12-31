# µOS++ IIIe tutorial — the RTOS one step at a time (Raspberry Pi 4 B)

Status: **complete** (2026-10-24). Step 0 (the port on one CPU) and all 19
lessons are done, each in a one-CPU and a four-CPU version, every README
opening with the theory, each passing under QEMU and on the board: 01
(bring-up), 02 (threads), 03 (priorities), 04 (clocks), 05 (mutex), 06
(priority inversion), 07 (semaphores), 08 (critical sections), 09 (condvar),
10 (flags), 11 (message queue), 12 (memory), 13 (timers), 14 (interrupts), 15
(thread control), 16 (sd card), 17 (parallel), 18 (balancing) and 19
(capstone: one application of many sources, the SD card and the USB device,
run with its host transfer by `19-capstone/run.sh`). This file is the plan
the lessons were built from, and the course index.

**Added for µOS++ 8.1** (in the suite only): lessons 20 (the POSIX layer) and 21 (network), and a
part marked "8.1" in the lessons 05, 06, 07 and 09 to 13: absolute deadlines
(`*_until`), the hand-off of semaphore tokens and pool blocks,
`mx_interruptible`, `priority_assigned ()` and `timer::start (first,
interval)`. The `RESULTS.md` files are the runs of October 2026, before these
parts.

## In the SMP suite: where things are now

The course was written in the AArch64 port's own repository. In the suite
(`micro-os-plus-iii-suite`, branch `smp-development-8.1`) it is in `rtos/tests`,
and the documents of the lessons still name the old places:

| In the lessons' documents                       | Now, in `rtos/tests/`                                      |
| ----------------------------------------------- | ---------------------------------------------------------- |
| `micro-os-plus-iii-aarch64/test/rpi4b/tutor/`   | `platforms/aarch64-rpi4b/tests/tutor/`                     |
| `test/rpi4b/include/`, `src/`, `tests.cmake`    | `platforms/aarch64-rpi4b/tests/`                           |
| `test/boards/rpi4b/src/`, `include/`            | `platforms/aarch64-rpi4b/src/`, `include/`                 |
| `test/boards/rpi4b/linker.ld`                   | `platforms/aarch64-rpi4b/device/linker-scripts/linker.ld`  |
| `micro-os-plus-iii-aarch64/test/CMakeLists.txt` | `board-tests/CMakeLists.txt`                               |
| `BOARD_TEST_NEED_DEVICES`                       | `UOS_TESTS_STORAGE`: the card through POSIX I/O, at `/sd/` |
| the capstone's gadget `2207:0019`               | `1d6b:0104`, with the host tool of `usb_big_test/host/`    |
| `test/boards/rpi4b/qemu.sh <test>`              | the CTest case `aarch64-rpi4b-<test>-qemu`                 |
| `test/boards/rpi4b/hw.sh <test> 180`            | the CTest case `aarch64-rpi4b-<test>-hwd`                  |

From `rtos/tests`, after the suite's one-time setup:

```sh
C=aarch64-rpi4b-cmake-gcc-debug
xpm run setup --config $C
xpm run build --config $C
ctest --test-dir build/$C -R '^aarch64-rpi4b-tutor-.*-qemu$'                   # all lessons
ctest --test-dir build/$C -R '^aarch64-rpi4b-tutor-02-threads-4cpu-qemu$' -V   # one lesson
```

The results recorded in the `RESULTS.md` files are those of the kernel before
8.1.

## 1. The idea

One small application grows through the whole course. It never changes its
subject — a set of samples, kept in an intrusive linked list, sorted, with
their maximum found, the results printed on the UART and, later, written to
the SD card — and each lesson adds **only RTOS behaviour** to it: one more
kernel object, one more way of sharing work, one more core. A reader can
`diff` lesson _N_ against lesson _N−1_ and see exactly what the new feature
costs and changes; the domain code stays out of the way.

Every lesson is a complete, bootable test that ends with a verdict, so the
course is also a regression suite: if a lesson passes, the feature it
teaches works on this board.

## 2. The shared base (`tutor/common/`)

Kept deliberately small, written once, used unchanged by every lesson:

| Piece                               | What it is                                                                                                                                                                                                                               | Why it is in the base                                                                                                        |
| ----------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------- |
| `sample`                            | `{ sample* next; uint32_t id; int32_t value; uint8_t region; uint64_t seal; }`                                                                                                                                                           | One node type for the whole course; the seal detects a node changed behind its owner's back.                                 |
| `intrusive_list<T>`                 | `push`, `unlink`, `count`, `find`, iteration over `T* next`                                                                                                                                                                              | No allocation by the list; where a node lives is the owner's choice — the course's thread on storage.                        |
| Three regions                       | a static array (`.data`, non-zero initializer), a local array (the thread's stack), `new` (the free store)                                                                                                                               | Every lesson places its samples in all three and checks each node lies in the region it claims (as `smp-list-storage-test`). |
| Algorithms                          | `sort_list()` (insertion sort on the list, stable), `max_of()`, `checksum()`                                                                                                                                                             | Deterministic work whose result is known in advance, so every lesson has an exact expected value.                            |
| Data generator                      | a fixed LCG: `generate(seed, n)`                                                                                                                                                                                                         | The same samples on every run and in every lesson.                                                                           |
| Console                             | `say(fmt, ...)`, integers only (no `%f`: newlib's dtoa shares state between cores and keeps heap)                                                                                                                                        | One line at a time from any thread; only `RESULT`/`FAIL`/`FATAL` lines reach semihosting (the board's rule).                 |
| Verdict                             | `check(cond, what)`, `finish()`                                                                                                                                                                                                          | Counts failed checks; prints `RESULT: PASS                                                                                   | FAIL (...)` and ends the run (`hw_result`). |
| SD log (from lesson 16)             | `sdlog.hpp`/`sdlog.cpp`: a logger thread owning the UART and FatFs on the existing FAT32 volume, files in `/tests`; the other threads `say()` lines through a message queue                                                              | One owner for the card; read back and CRC-checked at the end. Compiled only into the lessons that define `TUTOR_SD_LOG`.     |
| A second interrupt (from lesson 03) | `second_timer`: the core's ARM virtual generic timer (CNTV, GIC PPI INTID 27), period in µs, armed on and interrupting the core that starts it, its handler a lesson callback; `now_us()` reads the BCM2711 System Timer's 1 MHz counter | An interrupt source independent of the 1 ms tick (INTID 30): it makes preemption asynchronous and measurable (see below).    |

**The second interrupt.** The kernel's tick is the ARM generic timer's
_physical_ channel (CNTP, INTID 30). For the preemption lessons the course
adds an independent source: the same generic timer's _virtual_ channel
(CNTV, INTID 27), which no other code uses. Both are private to a core
(banked PPIs): `second_timer::start()` arms the timer of the core that calls
it, and its interrupts run there — the `4cpu` versions choose the core by
starting it from a thread pinned to that core. The board's dispatcher
already hands every interrupt it does not own to the weak
`port_external_irq_handler(intid)`, so the course adds the source without
touching the port.

The first design used the BCM2711 System Timer (the 1 MHz counter at
`0xFE003000`, compare channel C1, GIC shared interrupt INTID 97, routable to
any core). On the board it would work, but QEMU's `raspi4b` does not wire
the System Timer to the GIC: the compare matches (`CS.M1` is set) and no
interrupt is ever pending. The course keeps the System Timer's counter as
its common microsecond clock (`second_timer::now_us()`) and takes the
interrupt from CNTV, the same on QEMU and on the board.

The dispatcher takes one interrupt per entry (no nesting): "preemption" in
this course is a thread preempted by a higher-priority thread an interrupt
has woken, and the latency from the interrupt to that thread running is
what is measured.

### 2.1 The shared base in detail

`tutor/common/` is two files, compiled into every lesson by the build rule
in `micro-os-plus-iii-aarch64/test/CMakeLists.txt` (each lesson's sources
plus `tutor/common/*.cpp`, and `tutor/common/` on the include path):

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.hpp` — the
  declarations every lesson includes (`#include "tutor.hpp"`);
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp` — the
  definitions, and the start-up code.

Everything is in `namespace tutor`, except the start-up hooks the kernel
calls by name (`extern "C"`) and the lesson's banner.

#### `TUTOR_LESSON(text)` — the lesson's name

```cpp
#define TUTOR_LESSON(text) extern "C" const char tutor_lesson_banner[] = text
```

A lesson writes `TUTOR_LESSON ("01 bring-up");` once, at file scope. It
defines the C symbol `tutor_lesson_banner`, which `tutor.cpp` declares
`extern` and prints in the start-up banner, before the kernel runs:

```
+== RPi 4 B µOS++ tutorial : 01 bring-up (1 CPU) ==+
```

`PORT_BANNER_SHORT` (the board's name) and `TEST_NCPU_STR` (`OS_NCPU` as a
string, from `test/rpi4b/include/test-smp-boot.hpp`) complete the line, so
the banner itself says which build is running.

#### The regions: `region`, `in_data()`, `in_heap()`, `in_stack_of()`, `placed()`

```cpp
enum class region : std::uint8_t { stack, data, heap };
```

Each sample records where its owner put it; the checks compare that claim
with the address. The bounds come from the linker script
(`test/boards/rpi4b/linker.ld`) and from the kernel:

| Function             | True when the address is in | Bounds                                                                                                      |
| -------------------- | --------------------------- | ----------------------------------------------------------------------------------------------------------- |
| `in_data(p)`         | the data segment            | `__data_start` .. `__data_end` (symbols the linker script defines around `.data`)                           |
| `in_heap(p)`         | the free store              | `__heap_start` .. `__heap_end` (the linker's `.heap` section, handed to the kernel's allocator at start-up) |
| `in_stack_of(p, th)` | the stack of thread `th`    | `th.stack().bottom()` .. `th.stack().top()` (the kernel's record of that thread's stack)                    |

All three use the same half-open test, `lo <= p < hi`, on the addresses as
integers (`in_range()`, local to `tutor.cpp`). `placed(s, owner)` combines
them: it is true when the sample's seal is intact _and_ its address lies
in the region it claims — for a stack sample, in the stack of `owner`, the
thread that made it. A stack sample must be checked against its own
thread: another thread's stack is a different range. `region_name()` gives
`"stack"`, `".data"` or `"heap"` for the console.

Why it works: the three ranges are disjoint. `.data` holds initialised
statics; `.heap` is a separate linker section after the stacks; a thread's
stack is either a static array (in `.bss`, so in none of the other two) or,
when the kernel allocates it, in `.heap` — which is why a lesson that checks
stack samples gives its threads static stacks, or checks them with
`in_stack_of()` against the thread itself.

#### The node: `sample`

```cpp
struct sample {
  sample* next = nullptr;      // the intrusive link
  std::uint32_t id = 0xD47A;   // not zero: a static array of samples is in .data
  std::int32_t value = 0;
  region where = region::data;
  std::uint64_t seal_word = 0;
  void init (std::uint32_t id, std::int32_t value, region where);
  void seal (void);
  bool valid (void) const;
};
```

- `next` makes the list intrusive: no memory is allocated to link a sample.
- The default member initializers matter for storage: because `id` starts
  non-zero, a static `sample g_data[8];` is _constant-initialised_ with
  non-zero bytes, so the compiler puts it in `.data` (its bytes are in the
  image), not `.bss` (zero-filled at start-up). That is what makes it a
  real data-segment object for lesson 01's check.
- `init()` sets every field, clears `next` and seals.
- `seal()` stores a 64-bit FNV-1a hash of `id`, `value` and `where` in
  `seal_word`; `valid()` recomputes it and compares. A sample whose fields
  were changed without `seal()` — a stray write, a use after free, a race —
  no longer validates. A lesson that changes `value` on purpose calls
  `seal()` again, under the same lock as the change.

#### The list: `intrusive_list<T>`

A template, header-only (the compiler instantiates it for each `T`), for any
node type with a `T* next` member. It owns nothing and never allocates:

| Member         | What it does                                                                                                                                                                                                                                   | Cost |
| -------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---- |
| `head`         | the first node, or `nullptr`                                                                                                                                                                                                                   |      |
| `push(node)`   | prepends: `node->next = head; head = node;`                                                                                                                                                                                                    | O(1) |
| `unlink(node)` | walks the list through `T**` links (a pointer to the pointer that points at the current node), so the head and an inner node are unlinked the same way, with no special case; clears the node's `next`; false when the node is not in the list | O(n) |
| `count()`      | the number of nodes                                                                                                                                                                                                                            | O(n) |

`sample_list` is `intrusive_list<sample>`. The list has no lock: a lesson
that shares it between threads guards every access with one RTOS mutex
(lesson 05 onwards), and a node must be unlinked before its storage goes
away — before `delete`, before its thread's function returns.

#### The work: `generate()`, `sort_list()`, `max_of()`, `checksum()`

- `generate(seed, i)` — the value of sample `i`: the seed mixed with
  `i * 0x9E3779B9` (the golden-ratio constant, which spreads consecutive
  `i`), three steps of a linear congruential generator
  (`x = x * 1664525 + 1013904223`), then the top bits reduced to
  `0 .. 9999`. Deterministic: the same values on every run, in every
  lesson, on QEMU and on the board.
- `sort_list(list)` — an insertion sort on the links: it takes the nodes
  off the list one by one and inserts each into a second, sorted chain at
  its place, then makes that chain the list. No node is copied and nothing
  is allocated; only `next` pointers change. Order: by `value`, and by `id`
  among equal values (`before()`), so the result is unique and the sort is
  stable. O(n²), which is the point for a course: a fixed, known amount of
  work per sample.
- `max_of(list)` — one pass, keeping the first node with a strictly larger
  value; on a sorted list that is the first of the equal maxima, the one
  with the lowest id.
- `checksum(list)` — an order-sensitive 32-bit FNV-1a over `(id, value)`
  along the list (`mix()`): the same samples in another order give another
  checksum, so it checks the order as well as the content.

#### The reference: `reference()` and `expected`

```cpp
struct expected { std::uint32_t sorted_checksum; std::int32_t max_value; std::uint32_t max_id; };
expected reference (std::uint32_t seed, std::uint32_t first_id, std::uint32_t n);
```

The expected results computed a second, independent way: `n` samples with
ids `first_id ..` and their `generate()` values are sorted as `(value, id)`
pairs in two plain arrays (an array insertion sort, no list code), then the
checksum is taken along that order with the same `mix()`, and the maximum
is the first strictly larger value. A lesson compares the list's
`checksum()` and `max_of()` with these: a fault in the list code, in the
kernel or in the hardware shows as a mismatch. The arrays are `static`
(up to 4096 samples) to keep the caller's stack small.

#### The console and the verdict: `console()`, `check()`, `failures()`, `finish()`

- `console(fmt, ...)` comes from `test/rpi4b/include/test-console.hpp`: it
  formats into a 256-byte buffer, takes one mutex (`test::console_mutex()`)
  and writes the line to the UART, so lines from several threads or cores
  never mix. On the board the UART driver (`test/boards/rpi4b/include/uart.hpp`)
  also copies a line holding `RESULT`, `FAIL` or `FATAL` to semihosting —
  the one line the runner reads. The course prints integers only: newlib's
  `%f` shares one state between the cores and keeps the bignums it
  allocates (found in `smp-shapes-test`).
- `check(cond, fmt, ...)` prints `  [ok] what` or `  [BAD] what` and, when
  the condition is false, adds one to a failure counter (an atomic add, so
  threads on several cores may call it). It prints on the console, or
  through the function given to `set_output(out)` (from lesson 16: the SD
  log, while its logger runs; `nullptr` gives the console back).
- `failures()` reads that counter.
- `finish(summary)` ends the run: with no failure it prints
  `RESULT: PASS (summary)` and calls `hw_result::ok()`, otherwise
  `RESULT: FAIL (N failed checks)` and `hw_result::fail()`
  (`micro-os-plus-iii/test_smpl/include/hw_result.hpp`: the kernel's
  statistics, then a semihosting exit with the code, which ends the
  runner's OpenOCD or QEMU).
- `heap_bytes()` is the free store's allocated bytes
  (`os::rtos::memory::get_default_resource()->allocated_bytes()`): a lesson
  reads it before and after, and every allocation must be returned.
- `print_regions()` prints the three ranges, the stack one of the calling
  thread.

#### The second interrupt: `second_timer` (from lesson 03), `on_hardware`

- `second_timer::start(period_us, callback, arg)` reads the generic timer's
  frequency (`CNTFRQ_EL0`: 54 MHz on the board), converts the period to
  ticks, sets the first compare one period ahead (`CNTV_CVAL_EL0 =
CNTVCT_EL0 + ticks`), enables the timer (`CNTV_CTL_EL0 = 1`) and the PPI
  on the calling core (`gic::enable(27)`: its banked priority and enable
  bits). It must be called on the core that is to take the interrupts.
- On every interrupt the board's dispatcher (`port_isr_handler()` in
  `test/boards/rpi4b/src/rtos/port_isr.cpp`) acknowledges it in the GIC
  and, since 27 is not one of its own, calls `port_external_irq_handler(27)`
  — the strong definition in `tutor.cpp` replaces the board's weak, empty
  one. It calls `second_timer::handle()`, which moves the compare one
  period on (the PPI is level-sensitive: a compare in the future
  de-asserts it; when the handler is late it goes one period from _now_,
  so a late interrupt never causes a burst of catch-up interrupts), counts
  the interrupt and the core it ran on, and calls `callback(arg)` — in
  interrupt context, so the callback may only use the kernel's ISR-safe
  calls, such as a semaphore's `post()`. A thread that call makes ready is
  switched to on the way out of the interrupt (`_port_ctx_pending[cpu]`,
  set by `port::scheduler::reschedule()` in handler mode).
- `stop()` masks the timer (`CNTV_CTL_EL0 = IMASK`) and disables the PPI;
  it must run on the same core as `start()`.
- `now_us()` is the System Timer's counter (`0xFE003004`, 1 MHz, the same
  for all cores): the course's clock for timestamps and latencies.
- `count()` and `cpus_seen()` are the number of interrupts since
  `start()` and the mask of the cores they ran on.
- `on_hardware` is `true` in the `hwd` images (`HW_BUILD`) and `false` under
  QEMU, whose emulated cores are host threads: a lesson checks its timing
  bounds strictly only on the board.

#### The SD log: `sdlog` (from lesson 16)

`common/sdlog.hpp` and `sdlog.cpp`, compiled only into the lessons that
define `TUTOR_SD_LOG` (`test/rpi4b/tests.cmake`, which also puts them in
`BOARD_TEST_NEED_DEVICES`, linking the SD driver):

- `start(leaf, priority, core)` brings the card up on the board — init,
  mount the existing FAT32 partition (never formatted), `tests/`, the old
  `tests/<leaf>` removed — and creates the logger thread; under QEMU (no
  card) only the logger. It then routes `check()` through the log.
- `say(fmt, ...)` formats one line (at most 110 bytes) into a message and
  queues it: `try_send()`, then `send()` if the queue (64 slots) is full;
  true when it had to wait.
- The logger takes each line, prints it on the UART (on the board only
  there: a semihosting call per line through the probe costs more than the
  card), and gathers it in a 4 KiB buffer, appended to the file when full,
  after 500 ms without a line, and on `sync()`.
- `sync()` sends a request through the same queue and waits on a semaphore
  until the buffer is on the card; `stop()` does the same, then the logger
  returns and is joined and deleted.
- `verify(on_card, lines)` reads the file back: its size, CRC-32 and
  newlines must be those written, with no append failed.
- `stats()` — what the logger did (messages, newlines, bytes, write-outs by
  cause, write errors, the longest append, the cores it ran on);
  `logger()` — its thread; `set_observer(fn)` — called with every line.

#### The start-up: `os_startup_initialize_hardware()`, `main()`, `os_main()`

Every rpi4b test repeats the same start-up; the course writes it once, at
the end of `tutor.cpp`:

1. `startup.S` (`test/boards/rpi4b/src/startup.S`) runs from reset, on core
   0: exception level, stacks, the MMU (`test/boards/rpi4b/src/mmu.cpp`),
   `.bss` cleared, then the C++ run-time.
2. The kernel's start-up calls `os_startup_initialize_hardware_early()`
   (empty here) and `os_startup_initialize_hardware()`: the UART
   (`uart::uart1.init()`), the banner, the free store over the linker's
   `.heap` section (`os_startup_initialize_free_store(__heap_start,
__heap_end - __heap_start)`) and the exception vectors
   (`exception::init()`).
3. `main()`: the interrupt stack (from the linker's `__fiq_stack_top`,
   `__irq_stack_top`), `scheduler::initialize()`, the main thread on a
   static 8192-element stack — pinned to core 0 when the kernel is built for
   several CPUs (`th_cpu_affinity`, which exists only with
   `OS_USE_SMP_SCHEDULER`) — the idle thread
   (`os_startup_create_thread_idle()`), then `scheduler::start()`, which
   never returns.
4. The main thread runs `tutor_main_trampoline()`, which calls the lesson's
   `os_main()` and passes its return value to `std::exit()`.

So a lesson writes only `os_main()`. With one CPU that is all; with four,
the lesson itself releases cores 1–3 when it wants them
(`smp_install_boot_threads()`, `smp::start_secondary_cores()`,
`test_wait_secondaries()`), because releasing them is part of what an SMP
lesson teaches.

## 3. The lessons: each in two versions, one CPU and four CPUs

Every lesson is written twice, from the same base and the same algorithm:

- **`1cpu`** — the kernel built for one CPU (`OS_NCPU = 1`, the kernel's
  non-SMP scheduler; cores 1–3 never started). This is where an RTOS concept
  is first met on its own.
- **`4cpu`** — the kernel built for four CPUs (`OS_NCPU = 4`,
  `OS_USE_SMP_SCHEDULER`; cores 1–3 released by the test). The same program,
  with the work spread over the cores, and what SMP adds or changes for that
  concept (affinity, true parallelism, cross-core wake-ups, cache coherency).

The two versions of a lesson print the same results (the same sorted order,
maximum and checksum), so each lesson also checks that SMP changes nothing
but the timing. Each lesson folder holds `README.md` and its `README.pdf`,
`1cpu/main.cpp`, `4cpu/main.cpp` and `RESULTS.md` (both versions' board and
QEMU runs: date, time, verdict, the key console lines). Every run ends
within 3 minutes, the reset and the load included.

Every lesson README has the same sections, in this order:

1. **Theory** — the RTOS concept on its own, before any code: what the
   mechanism is for, how a real-time kernel implements it, its states and
   guarantees, the classic problems it solves or causes (for example
   preemption and response time, mutual exclusion, priority inversion and
   its protocols, deadlock, the producer/consumer bound), and what changes
   with several cores (true parallelism, cross-core wake-ups, affinity,
   caches and memory ordering).
2. **In µOS++** — the kernel's API for it, its options, and what the
   AArch64 port and the board add.
3. **The lesson** — what is new against the previous lesson (the diff), the
   code walk-through of `1cpu/main.cpp`, then of what `4cpu/main.cpp` does
   differently.
4. **The test** — what is checked, the expected result, and why it proves
   the concept works; what to look for on the UART.
5. **Running it** — the build and run commands of both versions, on QEMU
   and on the board.
6. **Results** — the summary of `RESULTS.md`, and what the numbers show.

| #   | Lesson               | New RTOS behaviour                                                                                                                                                  | `1cpu`: the application does                                                                                                                                                                    | `4cpu`: what SMP adds                                                                                                                       | PASS when (both)                                                                                                                          |
| --- | -------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------- |
| 01  | `bring-up`           | `os_main`, the main thread, the console                                                                                                                             | builds 3×8 samples (stack, `.data`, heap), links, sorts, finds the max                                                                                                                          | the same on core 0, then cores 1–3 started and their idle threads seen                                                                      | order, max, checksum exact; regions verified                                                                                              |
| 02  | `threads`            | `thread` with a static and with a heap stack, `join()`, return values, `yield()`                                                                                    | 4 workers sort and take the max of their own list; main merges                                                                                                                                  | the 4 workers pinned one per core (`cpu_affinity`), running at once                                                                         | merged result exact; heap back to its level                                                                                               |
| 03  | `priorities`         | priorities, preemption, run-time priority changes; the second interrupt (CNTV)                                                                                      | workers at low/normal/high run highest first, each to its end; the second interrupt wakes a high-priority responder that preempts a busy low thread; the order and the wake-up latency recorded | the three workers on cores 1–3 run at the same time; the interrupt, the responder and the busy thread on core 1, while main waits on core 0 | order as the priorities (per core) predict; 100 interrupts handled, each within 1 ms on the board                                         |
| 04  | `clocks`             | `sysclock`, `hrclock`, `rtclock`; `sleep_for`, `sleep_until`; timing code                                                                                           | the three clocks against the System Timer; the sort timed with `hrclock`; an absolute and a relative 100 ms sampler over a background load                                                      | part A also on core 1; three absolute samplers on cores 1–3, woken by core 0's tick                                                         | clocks keep the System Timer's time; `sleep_until` exact on its ticks, `sleep_for` drifts                                                 |
| 05  | `mutex`              | `mutex` (normal, errorcheck, recursive), `try_lock`, `timed_lock`                                                                                                   | 4 threads push on one shared list, first without a lock (a yield in the critical section: nodes lost), then with one; the three types; waiting with a limit                                     | the same 4 threads one per core: real contention; the holder on another core                                                                | no node lost under the mutex; the types' errors, the try and the timeout exact                                                            |
| 06  | `priority-inversion` | mutex protocols `none`, `inherit`, `protect`                                                                                                                        | L (low) holds the shared list's mutex 20 ms, H (high) asks for it, M (normal) computes 100 ms; once per protocol                                                                                | the same three on one core, then `none` with M moved to another core                                                                        | with `none` H waits M's 100 ms; with `inherit`/`protect` at most one critical section; no inversion with M elsewhere                      |
| 07  | `semaphores`         | binary and counting semaphores, `try_wait`, `timed_wait`, a post from an ISR                                                                                        | producer → 8-slot bounded buffer → consumer, 400 samples; the semantics; the second timer's ISR posting 50 times                                                                                | producer and consumer on cores 1 and 2, the ISR on core 0 and its waiter on core 2                                                          | every sample consumed, in order; never more than 8 in flight; every ISR post taken                                                        |
| 08  | `critical-sections`  | `interrupts::critical_section` vs `scheduler::critical_section` (and `uncritical_section`): what each excludes, what each costs                                     | a counter updated by a thread and by the second timer's ISR: lost updates under the scheduler lock, none under the interrupt lock; the ISR's latency and a woken high thread's, under each      | the scheduler lock of core 0 does not stop the other cores; the interrupt section and the kernel spinlock across cores                      | the ISR never interleaves the interrupt section; no switch inside the scheduler section; both latencies measured                          |
| 09  | `condvar`            | `condition_variable`, predicates, `notify_one/all`                                                                                                                  | the lesson 07 pipeline with a condition variable                                                                                                                                                | several consumers on several cores, `notify_all`                                                                                            | as lesson 07; no lost wake-up                                                                                                             |
| 10  | `flags`              | `event_flags` (any/all, auto-clear), thread flags                                                                                                                   | phases generate → sort → max started by flags                                                                                                                                                   | the phases on different cores                                                                                                               | every phase starts only after its inputs                                                                                                  |
| 11  | `message-queue`      | `message_queue`, priorities, timed send/receive                                                                                                                     | a 3-stage pipeline of sample ids                                                                                                                                                                | one stage per core                                                                                                                          | every id once; urgent messages overtake                                                                                                   |
| 12  | `memory`             | `memory_pool`, `first_fit_top`, `lifo`, `block_pool`, statistics                                                                                                    | samples from a pool instead of `new`                                                                                                                                                            | the pool shared by 4 cores                                                                                                                  | no overflow; every resource back to zero                                                                                                  |
| 13  | `timers`             | software `timer` (one-shot, periodic), callbacks                                                                                                                    | sampling driven by a periodic timer                                                                                                                                                             | the callbacks feeding workers on other cores                                                                                                | the expected tick count; callbacks never block                                                                                            |
| 14  | `interrupts`         | interrupt handlers and what they may call (the critical sections are lesson 08), ISR-safe posts, interrupt-to-thread latency                                        | the C1 interrupt and the tick both update a shared counter and wake threads; the latency is measured with and without a critical section held                                                   | C1 routed to each core in turn: an interrupt lock on one core does not stop the others; the kernel lock does                                | no lost update; latency within bound, and longer by the critical section's length                                                         |
| 15  | `thread-control`     | `suspend/resume`, `interrupt()`, `kill()`, states, stack usage, statistics                                                                                          | a worker paused, resumed, interrupted, killed                                                                                                                                                   | the same on a worker running on another core                                                                                                | every transition observed; stack high-water marks                                                                                         |
| 16  | `sd-card`            | a logger thread owning the SD card, the queue to it; who waits for whom (the owner above or below its clients); buffering and write-out                             | every line to the UART and to `tests/tutor16.log`; a burst into the queue with the logger above, then below the producer                                                                        | lines from three producers on cores 1–3 at once through the one logger on core 0                                                            | the queue's depth exactly absorbed; each producer's order kept; the log read back, size and CRC exact                                     |
| 17  | `parallel`           | splitting work, merging, measuring; the algorithm's gain against the CPUs'; Amdahl                                                                                  | the 4096-sample sort and max on one core (the reference time), then split in four on the same core and merged                                                                                   | the four parts one per core; the speed-up against the split on one core, and Amdahl's bound of the serial merge                             | every result the reference's; the split ≥ 3× and the parallel sorts ≥ 3× faster on the board                                              |
| 18  | `balancing`          | time slices among equals, threads without affinity, migration, fairness, affinity at run time                                                                       | 8 workers time-sliced on one core; their shares in 400 ms                                                                                                                                       | 8 floating workers spread over 4 cores, their shares; one moved to core 2, then 3, then freed                                               | every worker ran; shares within 10 %; the moved one ran where asked within 3 ms, nowhere else after                                       |
| 19  | `capstone`           | everything: thread churn, 3 regions, pools, queues, the SD log — and the USB device (a DWC2 gadget, bulk endpoints, as `rpi-zero-2w/usb_test`), owned by one thread | rounds of create/destroy on one core; a file from the host (`usb_test_host --big <file>`, from `luckfox-lyra/smp_test6/host/`) through the USB thread to the SD owner, stored in `tests/`       | the same over 4 cores: the USB service on core 0, the SD owner and the console writer on other cores                                        | lists, pools, heap back to baseline each round; SD log verified; the file on the card and its echo identical to the host's (size, CRC-32) |
| 20  | `posix`              | µOS++ 8.1's POSIX layer: `pthread_*`, `sem_*`, `pthread_cond_*`, `timer_*`, cancellation; what it leaves out (`mq_*`: `ENOSYS`)                                     | the list, the bounded buffer, a predicate and a timer once more, by their POSIX names                                                                                                           | the four pthreads pinned one per core with the native API                                                                                   | the reference checksum; every error and deadline as POSIX says                                                                            |
| 21  | `network`            | one owner of the network stack, messages to the workers, `receive_until ()` with a polled device, limits and timeouts of a service                                  | a TCP service on the board's Ethernet; four clients and a silent one on the PC (`21-network/run.sh`)                                                                                            | the owner on core 1, the workers on the others                                                                                              | every answer right, checked by the PC; the silent client closed; connections and heap back                                                |

## 4. Where it lives and how it is built

```
micro-os-plus-iii-aarch64/test/rpi4b/tutor/
├── README.md              this file: the plan, then the course index
├── common/                the shared base (section 2)
├── 01-bring-up/
│   ├── README.md          the lesson
│   ├── 1cpu/main.cpp      -> test tutor-01-bring-up-1cpu   (OS_NCPU = 1)
│   ├── 4cpu/main.cpp      -> test tutor-01-bring-up-4cpu   (OS_NCPU = 4, SMP)
│   └── RESULTS.md
│   ...
├── 19-capstone/
├── 20-posix/
└── 21-network/
```

**The two configurations.** The port already has the seam:
`board_test_ncpu()` in `test/rpi4b/tests.cmake` gives a test its CPU count,
and the build derives `OS_USE_SMP_SCHEDULER` from it (`uos_add_app()`). A
`-1cpu` test gets 1, a `-4cpu` test the board's 4. Each version is built
for the board (`-hwd`) and for QEMU (`-qemu`), so every lesson is four
images: `tutor-NN-name-{1cpu,4cpu}-{hwd,qemu}`, all from the one
`aarch64-rpi4b` build folder.

**Step 0 — the AArch64 port on one CPU (a prerequisite).** Today the C++
AArch64 port builds only for 4 CPUs. A test built with `OS_NCPU = 1`
(`smp_test0`, tried on 2026-10-22) fails to compile in three files:
`src/rtos/os-core.cpp` (8 errors), `test/boards/rpi4b/src/port_sys.cpp` and
`test/boards/rpi4b/src/smp.cpp` (1 each). The per-CPU arrays are
initialised with four values, and `os-core.cpp` uses the SMP scheduler's
per-CPU `current_thread` array, which the non-SMP kernel declares as a
single object. Step 0 makes the port build and run with one CPU (the
kernel's non-SMP branch, the start-up without releasing cores 1–3), then
re-runs the existing rpi4b tests to show the 4-CPU build is unchanged.

**Other build changes.** Only the folders directly under `test/rpi4b/` are
tests today, so both
`micro-os-plus-iii-aarch64/test/CMakeLists.txt` (the images) and
`micro-os-plus-iii/tests/platforms/aarch64-rpi4b/CMakeLists.txt` (the CTest
cases) learn to take `tutor/NN-*/{1cpu,4cpu}/` as tests, with
`tutor/common/` added to their sources and include path. The SD lessons
(16, 19) join `BOARD_TEST_NEED_DEVICES` and define `TUTOR_SD_LOG` (the
course's SD log, `common/sdlog.cpp`); the capstone (19) also links the USB
device driver. A lesson runs on the board through
`test/boards/rpi4b/hw.sh tutor-NN-name-1cpu 180` (and `-4cpu`), under QEMU
through `test/boards/rpi4b/qemu.sh`.

## 5. Results

- **On the board** the console is on the UART; only the verdict line
  reaches semihosting. A lesson's `RESULTS.md` therefore records the
  board's verdict and time from the runner, and the full console from the
  QEMU run (QEMU mirrors every line), for every lesson QEMU can run.
- Both versions run on QEMU and on the board. Lessons with the SD card run
  their SD part only on the board (the QEMU image has no card, as
  `smp-shapes-test`).
- Step 0 comes first. Then lessons are written and run one at a time, in
  order, both versions; a lesson is only started once the previous one
  passes on the board.

## 6. Open points

- Step 0 changes the port's core (`src/rtos/os-core.cpp`) and the board's
  start-up, shared by every rpi4b test: the existing tests are re-run on
  the board after it.
- 19 lessons as above, or fewer.
- The capstone (19) includes the USB device. Its device side follows
  `test/rpi-zero-2w/usb_test` (the DWC2 driver,
  `micro-os-plus-iii-devices/src/usb_dwc2.cpp`; one owner per device, the
  queues between them), its host side is the Luckfox Lyra's
  `usb_test_host --big <file>`. On the Pi 4 the DWC2 core is behind the
  USB-C socket, at the BCM2711's address (`0xFE980000`, not the BCM2837's),
  and that socket is also the board's power input: the board is powered
  through the GPIO header (or a power/data splitter), the host cable on
  USB-C. QEMU's raspi4b has no device-mode DWC2: the USB part runs on the
  board only.
- Whether the lessons' READMEs also get PDFs, like the rest of the docs.
- Whether the C API (`os_thread_create()` & co.) gets a lesson of its own.
