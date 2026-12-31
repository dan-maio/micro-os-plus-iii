# Lesson 19 — The capstone: one application, every piece of the course, and a USB device

## 1. Theory

### From lessons to an application

Every lesson so far was one file that showed one mechanism. A real
application is many files, and the question becomes **where each piece
belongs**. The capstone is organised the way an embedded application usually
is, by domain:

| Domain | Files | What it owns |
|---|---|---|
| `core/` | `config.hpp`, `threads.*` | the numbers (sizes, files, priorities) and *where* each kind of thread runs for the build's CPU count |
| `data/` | `samples.*` | where the data lives: a static array, a stack, `new`, a memory pool |
| `pipeline/` | `pipeline.*` | one unit of work: producers → queue → consumer, checked against a reference |
| `churn/` | `churn.*` | the work repeated, threads created and destroyed, everything back to its baseline after each round |
| `storage/` | `storage.*` | the SD card's one owner, the log, the USB file |
| `usb/` | `usb_link.*`, `big_transfer.*` | the USB device, its service thread and interrupt, the transfer protocol |

`capstone.cpp` only orders them; `1cpu/main.cpp` and `4cpu/main.cpp` are just
the entry points. Nothing in a domain knows the CPU count except through
`core/config.hpp`: the same sources build both versions.

### One owner per device, again — and two devices

Lesson 16's rule — one thread owns a device, the others send it requests —
now applies twice:

- the **SD card** is owned by the logger thread (the course's SD log): it
  prints and logs every line, and it also writes the USB file;
- the **USB device** is owned by the USB service thread, pinned to core 0,
  where its interrupt is routed: it answers the host's control requests and
  runs the transfer.

The two owners talk through a queue, never by touching each other's device.

### A USB device on the Pi 4

USB is asymmetric: one **host** (the PC) and **devices**. The Pi 4's four
USB-A ports are host ports (the VL805 controller): they can never act as a
device. The BCM2711's own controller, a DWC2 OTG core, is wired only to the
**USB-C** socket — which is also the power input. So the PC's cable goes into
USB-C, and the board is powered through the GPIO header or a USB-C power/data
splitter.

As a device, the Pi presents itself (descriptors), lets the host give it an
address and a configuration over **endpoint 0** (control transfers: a SETUP,
an optional data stage, a status stage), and then moves data over two
**bulk endpoints**: OUT (host → device, 0x01) and IN (device → host, 0x81),
512-byte packets at high speed. The host polls; the device answers each
token with data, an ACK, or a **NAK** — "not now".

### A device must not leave the bus waiting

A NAK is legal, and the host retries. But the host does not wait forever:
on this PC, through a hub, a device that NAKed for 20 ms between blocks was
fine, one that NAKed for 50 ms made the host give up with I/O errors. Writing
32 KiB to the SD card takes longer than that. So the USB thread must never
wait for the card: it receives straight into the blocks of a **ring** of
buffers (16 × 32 KiB), hands each full block to the card's owner **without
waiting**, and goes on with the next one. A counting semaphore of free
blocks paces the two sides; the USB thread waits only if every block is still
waiting for the card. This is the producer/consumer bound of lessons 07 and
11, used to decouple a fast, impatient device from a slow one.

## 2. In µOS++

- Everything of the course: `thread` with priorities and affinity,
  `message_queue_inclusive`, `semaphore_counting`, `memory_pool`, `join ()`,
  the heap's allocated bytes, the course's regions and reference
  (`tutor/common/tutor.*`) and SD log (`tutor/common/sdlog.*`).
- The SD log, new for this lesson: `write_file ()`, a file kept open and
  written in pieces (`stream_open ()`, `stream_write ()`, `stream_close ()`),
  `stream_write_async (data, len, done)` (written in the logger's turn, then
  `done` posted), `file_crc ()`, `crc32 ()`.
- `tutor_external_irq (intid)` (weak, `tutor/common/tutor.cpp`): every
  interrupt but the second timer's goes to the lesson — here the USB core's.
- The USB driver, `micro-os-plus-iii-devices/src/usb_dwc2.cpp`
  (`drivers/src/` here is a link to it), written for `rpi-zero-2w/usb_test`
  and made to serve the Pi 4: `init ()`, `service_thread_body ()`,
  `set_configured_callback ()`, `ep_read ()`, `ep_write ()`,
  `ep_write_stream ()`, `isr ()`; the identity from `USB_DWC2_VID` /
  `USB_DWC2_PID` (here `2207:0019`, what the host tool looks for).
- The SoC: `soc/bcm2711/include/bcm2711.hpp` (`USB_BASE`, `INTID_USB` = 105),
  `gic400.hpp` (`gic::enable_spi ()`).
- The build (`test/rpi4b/tests.cmake`): the lesson in
  `BOARD_TEST_NEED_DEVICES`, its `app/` tree added to both versions
  (`board_test_sources`, `board_test_includes`), the USB driver linked
  (`aarch64-rpi4b-usb`), `TUTOR_SD_LOG` and the identity defined.
- The host side: `usb_test_host --big <file>`
  (`micro-os-plus-iii-aarch32/test/luckfox-lyra/smp_test6/host/`): a 512-byte
  header `[0x02, length]`, the file streamed, every byte echoed back and
  compared, a final `[0x02, count, 'O', 'K']`.

## 3. The lesson

`capstone::run ()` (`app/capstone.cpp`):

1. (four CPUs) cores 1–3 released;
2. the card and its owner, the logger: every line from here on is logged;
3. the USB device up — on the board; under QEMU `init ()` reports "no USB
   device mode" — and `tests/usbfile.bin` created and kept open, so that the
   host can send its file while the rest runs;
4. **the churn**: 8 rounds. Each round four producers make 64 samples each
   from their source — the static array, their own stack, `new`, the pool —
   and send their addresses through a 32-slot queue to a consumer, which
   checks every sample lies in its source's region, links them into one
   list, sorts it, takes its maximum and compares with the reference; then it
   releases the producers, which give their samples back. After each round:
   the heap at its level, the pool empty. Four CPUs: producer *k* on core
   *k*, the consumer floating;
5. **the USB transfer**, waited for (at most 100 s): the file received into
   the ring, echoed at once, block by block to the card's owner, the ack;
6. the logger stopped; the log read back (size, CRC-32, lines) and the USB
   file read back (size and CRC-32 against what was received); the verdict.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, *Files in the
build*), with this lesson's own sources in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/19-capstone/1cpu/main.cpp` (or `4cpu/main.cpp`), and `app/`: `capstone.cpp`, `capstone.hpp`, `core/config.hpp`, `core/threads.cpp`, `core/threads.hpp`, `data/samples.cpp`, `data/samples.hpp`, `pipeline/pipeline.cpp`, `pipeline/pipeline.hpp`, `churn/churn.cpp`, `churn/churn.hpp`, `storage/storage.cpp`, `storage/storage.hpp`, `usb/usb_link.cpp`, `usb/usb_link.hpp`, `usb/big_transfer.cpp`, `usb/big_transfer.hpp`
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp`, `sdlog.cpp`, `sdlog.hpp`
- `micro-os-plus-iii-aarch64/test/rpi4b/tests.cmake`
- the card: `micro-os-plus-iii-devices/src/sd.cpp`, `include/sd.hpp`, `fatfs/fatfs_hw.cpp`, `include/fatfs_hw.hpp`, `fatfs/ff.c`, `fatfs/ffconf.h`, `fatfs/diskio_sd.cpp`
- the USB device: `micro-os-plus-iii-devices/src/usb_dwc2.cpp`, `include/usb_dwc2.hpp`; `micro-os-plus-iii-aarch64/soc/bcm2711/include/bcm2711.hpp`, `gic400.hpp`, `mailbox.hpp`, `soc/bcm2711/src/mailbox.cpp`
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-mqueue.cpp`, `os-mempool.cpp`, `os-semaphore.cpp`, `os-thread.cpp`, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- (on the board) the USB device is up and `tests/usbfile.bin` is created;
- the pool is created; all 8 rounds give the reference's result, every
  sample lies where its source says, after every round the heap is back and
  the pool empty, 40 threads created and destroyed; (4 CPUs) the producers
  ran on all four cores;
- (on the board) the host's file arrived: every byte received, echoed and
  stored; the log read back as written; the USB file read back with the size
  and CRC-32 received;
- the heap is back to its level; (4 CPUs) cores 1–3 joined.

And on the host, `usb_test_host --big` reports every echoed byte identical
and the ack `status OK`.

## 5. Running it

The board needs its SD card, and the PC's USB cable on the **USB-C** socket
(the board powered through the GPIO header or a power/data splitter). Power
the board off and on before each run. From `micro-os-plus-iii/tests`:

```sh
cd micro-os-plus-iii/tests
export PATH=$HOME/.local/xPacks/@xpack-dev-tools/aarch64-none-elf-gcc/15.2.1-1.1.1/.content/bin:$PWD/xpacks/.bin:$PATH
cmake -S . -B build/aarch64-rpi4b-cmake-gcc-debug -G Ninja \
  -D CMAKE_BUILD_TYPE=Debug -D PLATFORM_NAME=aarch64-rpi4b -D ENABLE_HW_TESTS=ON \
  -D CMAKE_TOOLCHAIN_FILE=$PWD/xpacks/@micro-os-plus/build-helper/cmake/toolchains/aarch64-none-elf-gcc.cmake
ninja -C build/aarch64-rpi4b-cmake-gcc-debug \
  tutor-19-capstone-1cpu-hwd tutor-19-capstone-1cpu-qemu \
  tutor-19-capstone-4cpu-hwd tutor-19-capstone-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-19-capstone-1cpu
test/boards/rpi4b/qemu.sh tutor-19-capstone-4cpu
# the board AND the host transfer, in one go:
test/rpi4b/tutor/19-capstone/run.sh 1cpu
test/rpi4b/tutor/19-capstone/run.sh 4cpu
```

`run.sh` builds `usb_test_host` once (into `/tmp/uos-capstone-usb/`), makes a
512 KiB random file there, starts the board run (`test/boards/rpi4b/hw.sh`),
waits until the runner has started the image and then for the gadget
(`2207:0019`) on the host's bus, sends the file with
`--big`, and prints the board's read-back lines, its verdict and
`host: PASS|FAIL; board: PASS|FAIL`. With a second CMSIS-DAP probe on the
host, set `UOS_HW_ADAPTER_SERIAL=<the Pi's probe serial>` (lesson 17).

## 6. Results

Both versions PASS on the board, the USB transfer included, and under QEMU
(no card, no device-mode USB) (2026-10-24): 13 s and 15 s on the board. Every
round gave the reference's result, no sample out of place, the heap back and
the pool empty after each of the 8 rounds, 40 threads created and destroyed.
Through a hub at high speed the host sent 512 KiB, received the identical
echo at 6.6–6.9 MB/s each way, and the ack; the card then held the 524288
bytes with the CRC-32 received. See [`RESULTS.md`](RESULTS.md).

### What this lesson found

The USB device, brought up here on the Pi 4 for the first time, took most of
the lesson:

- **The cable has to be on USB-C.** The first runs had it in a USB-A port —
  a host port, where nothing can ever enumerate. The driver's registers said
  so plainly: device mode, attached, no bus reset ever seen.
- **EP0 lost its SETUPs under load** (a driver bug, fixed in
  `micro-os-plus-iii-devices`, and ported to the Desktop workspace). In
  buffer-DMA mode the receipt of a SETUP also raises a transfer-complete
  before the SETUP-phase-done interrupt; the driver took every EP0 OUT
  completion for the end of a status stage and re-armed, and with the churn
  running it left EP0 OUT disabled, the next SETUP stuck in the RX FIFO: the
  host's descriptor reads and SET_CONFIGURATION timed out. EP0 OUT now records
  what it is armed for.
- **The trailing zero-length packet.** `ep_write ()` ends a multiple of 512
  bytes with a zero-length packet; in an echo the host reads as one stream,
  the last one was still queued when it read the ack. `ep_write_stream ()`
  sends none.
- **The bus must not wait for the card.** Storing each 32 KiB block before
  the next — first opening, appending and closing the file each time, then
  with the file kept open — made the host give up after 160–288 KiB, always
  at a block boundary. Experiments placed the limit: a 5 ms or 20 ms pause per
  block passed, a 50 ms one failed, with or without the card. The ring of
  buffers, the card's owner writing asynchronously, ended it.
- `run.sh` first looked for the gadget as soon as it started the runner and
  found the one a previous run had left on the bus, just as the runner's
  reset removed it (found by the Zig version). It now waits until the runner
  has started the new image.
- The Zero 2 W's `usb_test` cannot be built in this workspace (no
  `soc/bcm2837/`); the driver changes were checked on it in the Desktop
  workspace instead, where its `usb_test` (aarch64 and aarch32) passes.
