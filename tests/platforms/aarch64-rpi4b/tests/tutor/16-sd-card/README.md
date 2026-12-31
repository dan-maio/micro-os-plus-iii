# Lesson 16 — The SD card: one owner, a queue to it, the log read back

## 1. Theory

### A device has one owner

The SD card is a state machine: a command, its response, the data blocks, a
wait while the card programs them. Two threads that drive it at once mix
their commands, and the card answers neither. The FAT file system above it
is the same: FatFs keeps one window of the FAT and of the directory in
memory, and it is built here without its own locking (`FF_FS_REENTRANT 0`).
The rule is therefore the one of lesson 11's pipeline: **one thread owns the
card**, and the others **send it requests through a message queue**. The
owner here is a _logger_: every other thread hands it lines; it prints them
on the UART (which it owns too) and writes them to a file on the card.

The queue gives the order: one producer's lines are taken in the order it
sent them; lines of several producers are mixed as they arrive, but a line
is never cut by another.

### What the producer waits for

`say()` copies the line into the queue and returns: it does not wait for
the UART or the card, as long as there is a free slot. Who runs next
depends on the priorities:

- the logger **above** the producer runs as soon as a line is in the queue:
  it prints it, and only then does the producer go on. On one CPU the
  producer pays for every line's UART time;
- the logger **below** the producer runs only when the producer waits. A
  burst then goes into the queue at full speed, until the queue is full.
  From then on every line waits for a slot, and a slot is freed only when
  the logger has printed a line: **the producer goes at the logger's pace**.

A queue absorbs bursts; it does not make a slow consumer fast. Its depth is
the burst it can take without making the producer wait.

### Buffering, and when the lines reach the card

The card is written in 512-byte sectors, and appending to a file costs a
FAT and directory update besides: milliseconds, whatever the size. So the
logger gathers the lines in a 4 KiB buffer and appends the buffer to the
file:

- when the buffer is **full**;
- after half a second **without a line** (a `timed_receive` timeout), so that
  a quiet program's last lines do not wait in memory;
- on **request**: `sync()` sends a request through the same queue — so it is
  served after every line sent before it — and waits on a semaphore until
  the logger has written the buffer out.

Each append opens the file, writes, and closes it: once it returns, the
lines are on the card, the FAT and the directory updated. A line still in
the queue or in the buffer is lost if the board stops.

### The read-back

A log is only useful if what is on the card is what was written. The
logger keeps a running CRC-32 of every byte it appended; at the end the
file is read back and its size, CRC-32 and newline count compared with
those written.

## 2. In µOS++

- `message_queue_inclusive<T, N>` — the queue with its storage inside;
  `try_send ()` (`EWOULDBLOCK` when full), `send ()` (waits for a slot),
  `timed_receive (&m, ms)` (`ETIMEDOUT`).
- `semaphore_binary` — the logger's acknowledgement of a `sync`.
- `th.priority (p)` — the logger's priority changed at run time.
- The course's SD log, `tutor/common/sdlog.hpp` / `sdlog.cpp` (shared with
  lesson 19): `sdlog::start (leaf, priority, core)`, `say (fmt, ...)` (true
  when it had to wait), `sync ()`, `stop ()`, `verify (on_card, lines)`,
  `stats ()` (lines, bytes, write-outs by cause, the longest append),
  `logger ()`, `set_observer (fn)` (sees every line before it is printed).
  While it runs, `tutor::check ()` prints through it (`tutor::set_output ()`).
- The card: `micro-os-plus-iii-devices/src/sd.cpp` (EMMC2, `sd::SdCard`),
  `micro-os-plus-iii-devices/fatfs/fatfs_hw.cpp` (`mount_volume`,
  `ensure_tests_dir`, `append_file`, `file_size`, `load_file`) over FatFs
  R0.15a, 8.3 names, on the card's existing FAT32 partition — never
  formatted; every file under `tests/`.

## 3. The lesson

**`1cpu/main.cpp`.** The card is brought up (init, mount, `tests/`, the old
`tests/tutor16.log` removed), then the logger is started at `above_normal`.
From then on every line of the lesson goes through it.

- _Part A, the owner above._ The main thread (`normal`) says 40 lines; after
  each `say ()` it checks the logger has taken that line.
- _Part B, the owner below._ The logger is lowered to `below_normal`; the main
  thread says 300 lines in a burst, and notes which `say ()` had to wait.
  Then one line and 1.2 s of quiet: the buffer is written out once.
- _The read-back._ `stop ()` (the logger writes out the rest and returns),
  then `verify ()`; the parts' results are printed again on the console.

**`4cpu/main.cpp`** first releases cores 1–3; the logger and the main thread
stay on core 0, so parts A and B are the same. And **part C**: three
producers, one on each of cores 1–3, wait at a start line, then say 100
lines each at once; an observer in the logger checks each producer's
sequence numbers and counts how often consecutive lines came from different
cores.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, _Files in the
build_), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/16-sd-card/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/sdlog.cpp`, `sdlog.hpp` (the logger), `tutor.cpp`, `tutor.hpp` (`set_output ()`, `second_timer::now_us ()`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tests.cmake` (the lesson in `BOARD_TEST_NEED_DEVICES`, and `TUTOR_SD_LOG`)
- the card: `micro-os-plus-iii-devices/src/sd.cpp`, `include/sd.hpp`, `fatfs/fatfs_hw.cpp`, `include/fatfs_hw.hpp`, `fatfs/ff.c`, `fatfs/ffconf.h`, `fatfs/diskio_sd.cpp`
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-mqueue.cpp`, `os-semaphore.cpp`, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- the card came up (on the board);
- part A: each of the 40 lines was taken before its `say ()` returned, none
  waited;
- part B: the first 65 lines went in without waiting — one handed straight to
  the logger, which was already waiting in `receive ()`, then 64, the queue's
  depth — the logger having printed none of them; each of the other 235 waited
  for a slot; one quiet half second wrote the buffer out exactly once;
- (4 CPUs) part C: each producer ran on its core; all 300 lines arrived,
  each producer's in its order; they arrived mixed (more than 2 producer
  switches); the producers waited for slots; the logger ran only on core 0;
- the buffer was written out when full and on every sync; on the board, the
  file read back has the size, CRC-32 and newlines written, and no append
  failed;
- the heap is back to its level, but for the file objects the file system keeps; (4 CPUs) cores 1–3 joined.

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
  tutor-16-sd-card-1cpu-hwd tutor-16-sd-card-1cpu-qemu \
  tutor-16-sd-card-4cpu-hwd tutor-16-sd-card-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-16-sd-card-1cpu
test/boards/rpi4b/qemu.sh tutor-16-sd-card-4cpu
test/boards/rpi4b/hw.sh   tutor-16-sd-card-1cpu 180
test/boards/rpi4b/hw.sh   tutor-16-sd-card-4cpu 180
```

The board needs its SD card (the boot card: the lesson writes only
`tests/tutor16.log`). On the board the logger's lines go to the UART only —
a semihosting call per line through the probe would cost more than the
card — so the runner's log holds the lines printed after the logger stops:
the parts' results again, the read-back and the verdict.

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-24): 11 s and 13 s
on the board. On the board a 17-character line costs 1.5 ms of UART time (115200 baud):
the producer paid it for every line in part A, and from the 65th line on in
part B (1.7 ms each), while the first 64 took 1 µs each. The card came up
in 22 ms; the longest append took 19–24 ms. With four CPUs the three
producers' 300 lines arrived in their order, switching producer 299 times —
the logger served the three cores in turn. The log read back intact: 6870 B
and 355 lines (one CPU), 13801 B and 666 lines (four). See
[`RESULTS.md`](RESULTS.md).

These results are those of the kernel before 8.1, where the first line took a
slot like any other: 64 lines queued and 236 waited. Since upstream's #198 a
message sent to a waiting receiver is copied straight into its buffer, so the
numbers are 65 and 235.

### What this lesson found

- **A kernel bug in the message queue.** Part B's first version found 65
  lines queued without waiting, not 64. A `send ()` or `receive ()` that
  succeeds _after waiting_ — the second time round its loop — may resume a
  thread on the other side, as on the first attempt; but it returned
  without the `reschedule ()` the first attempt does. So the main thread,
  resumed by the logger's first `timed_receive ()` after a wait, stayed
  ready while the lower logger went on — printing a line, taking the next —
  until its next kernel call. Fixed in all four loops of
  `micro-os-plus-iii/src/rtos/os-mqueue.cpp` (`send`, `timed_send`,
  `receive`, `timed_receive`), here and in the Desktop workspace. The Zig
  kernel already rescheduled after every successful wait.
- **Starting three producers.** Created one after the other, the first
  producer filled the queue at once; the logger, above the main thread on
  core 0, then kept core 0 busy, and the main thread created the next
  producer only when the first one had finished (Zig, on the board: no
  mixing). The producers now wait at a start line until all three exist.
