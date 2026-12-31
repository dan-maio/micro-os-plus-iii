# Lesson 19 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `run.sh`: board + host transfer) |
|---|---|---|
| `tutor-19-capstone-1cpu` | PASS (no card, no USB device) | PASS, 13 s; host: 512 KiB echoed identical, 6.71 MB/s each way |
| `tutor-19-capstone-4cpu` | PASS (no card, no USB device) | PASS, 15 s; host: 512 KiB echoed identical, 6.79 MB/s each way |

Run on 2026-10-24, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`). The PC's cable on the Pi's USB-C socket through a USB-C
power/data splitter and a USB hub, high speed. The host side is
`usb_test_host --big` on a 512 KiB random file.

On the board the logger's lines (the rounds, the transfer) reach only the
UART; the board consoles below are the main thread's console lines: the
start, then, after the logger stopped, the read-back and the verdict. The
QEMU consoles have every line.

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| rounds as the reference / clean / misplaced | 8 / 8 / 0 | 8 / 8 / 0 | 8 / 8 / 0 | 8 / 8 / 0 |
| threads created and destroyed | 40 | 40 | 40 | 40 |
| USB: received, echoed (host check) | 524288 B, identical | 524288 B, identical | — | — |
| tests/usbfile.bin read back | 524288 B, crc `37f4eafa` = received | 524288 B, crc `7aa889c9` = received | — | — |
| tests/tutor19.log read back | 1800 B, 27 lines, as written | 1840 B, 28 lines, as written | — | — |
| heap before the pool and rounds / at the end | 25384 / 25384 B | 26152 / 26152 B | 25144 / 25144 B | 25904 / 25904 B |

The host's end of the 4 CPU run (`run.sh 4cpu`):

```
Streaming 524288 bytes from 'usbfile.bin' (echo -> 'usbfile.bin.bak')...
All 524288 bytes sent, draining echo...
Round-trip 0.08 s  (6.79 MB/s each way)
ACK: count=524288, status OK
Saved 524288 echoed bytes to 'usbfile.bin.bak'
PASSED: all 524288 bytes match
host: PASS; board: PASS
```

On the way (see the README): a pause in serving the bus while the PC streams
was measured at 5 ms (pass), 20 ms (pass) and 50 ms (fail: I/O errors after
160–288 KiB, always at a 32 KiB block boundary); without the ring, storing
each block made the transfer fail the same way.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 19 capstone (1 CPU) ==+

Lesson 19, one CPU: the capstone -- threads, regions, a pool, queues, the SD card and the USB device.
  .data   0009b550 .. 0009c290
  heap    00402000 .. 04402000
  stack   001250c0 .. 001350b8 (thread main)

-- the card: init, mount the FAT32 volume, tests/ ready
  the churn: 8 rounds, 8 as the reference, 8 clean, 0 misplaced, 40 threads
  tests/tutor19.log: 1800 B, 27 lines (27 written); as written
  [ok] the log read back: its size, CRC-32 and lines are those written
  USB: 524288 B received, crc 37f4eafa; tests/usbfile.bin on the card: 524288 B, crc 37f4eafa
  [ok] the USB file read back from the card: its size and CRC-32 are those received
  heap: 25384 B before the pool and the rounds, 25384 B at the end
  [ok] the heap is back to its level
RESULT: PASS (the capstone: rounds, regions, pool, queues, SD log and USB file verified; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 19 capstone (4 CPU) ==+

Lesson 19, four CPUs: the capstone -- threads, regions, a pool, queues, the SD card and the USB device.
  .data   0009c120 .. 0009ce70
  heap    00406000 .. 04406000
  stack   00129148 .. 00139140 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler

-- the card: init, mount the FAT32 volume, tests/ ready
  the churn: 8 rounds, 8 as the reference, 8 clean, 0 misplaced, 40 threads
  tests/tutor19.log: 1840 B, 28 lines (28 written); as written
  [ok] the log read back: its size, CRC-32 and lines are those written
  USB: 524288 B received, crc 7aa889c9; tests/usbfile.bin on the card: 524288 B, crc 7aa889c9
  [ok] the USB file read back from the card: its size and CRC-32 are those received
  heap: 26152 B before the pool and the rounds, 26152 B at the end
  [ok] the heap is back to its level
RESULT: PASS (the capstone: rounds, regions, pool, queues, SD log and USB file verified; four CPUs)
```

## One CPU (QEMU)

```
+== RPi 4 B µOS++ tutorial : 19 capstone (1 CPU) ==+

Lesson 19, one CPU: the capstone -- threads, regions, a pool, queues, the SD card and the USB device.
  .data   00097130 .. 00097e50
  heap    003fd000 .. 043fd000
  stack   0011fe70 .. 0012fe68 (thread main)

-- the card: none in this image (QEMU): the lines go to the UART only
  the logger owns the UART and the card (tests/tutor19.log); the USB file goes to tests/usbfile.bin

-- the USB device: the DWC2 gadget behind the USB-C socket, 2207:0019
  not up: no USB device mode (QEMU has no device-mode DWC2)
  [ok] the sample pool, on the heap: 64 blocks

-- the churn: 8 rounds of 4 producers (static, stack, new, pool) and one consumer
  round 0: 256 samples as the reference, max 9975 (id 188); 0 misplaced; heap back, pool empty; cores 0000
  round 1: 256 samples as the reference, max 9976 (id 159); 0 misplaced; heap back, pool empty; cores 0000
  round 2: 256 samples as the reference, max 9904 (id 211); 0 misplaced; heap back, pool empty; cores 0000
  round 3: 256 samples as the reference, max 9967 (id 2); 0 misplaced; heap back, pool empty; cores 0000
  round 4: 256 samples as the reference, max 9926 (id 211); 0 misplaced; heap back, pool empty; cores 0000
  round 5: 256 samples as the reference, max 9929 (id 18); 0 misplaced; heap back, pool empty; cores 0000
  round 6: 256 samples as the reference, max 9939 (id 243); 0 misplaced; heap back, pool empty; cores 0000
  round 7: 256 samples as the reference, max 9974 (id 57); 0 misplaced; heap back, pool empty; cores 0000
  [ok] every round's result was the reference's (8 of 8)
  [ok] every sample lay where its source says
  [ok] after every round the heap was back and the pool empty
  [ok] 40 threads created and destroyed

-- the card read back
  the churn: 8 rounds, 8 as the reference, 8 clean, 0 misplaced, 40 threads
  heap: 25144 B before the pool and the rounds, 25144 B at the end
  [ok] the heap is back to its level
RESULT: PASS (the capstone: rounds, regions, pool, queues; no SD card, no USB device under QEMU; one CPU)
```

## Four CPUs (QEMU)

```
+== RPi 4 B µOS++ tutorial : 19 capstone (4 CPU) ==+

Lesson 19, four CPUs: the capstone -- threads, regions, a pool, queues, the SD card and the USB device.
  .data   00097cf0 .. 00098a20
  heap    00402000 .. 04402000
  stack   00124eb8 .. 00134eb0 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler

-- the card: none in this image (QEMU): the lines go to the UART only
  the logger owns the UART and the card (tests/tutor19.log); the USB file goes to tests/usbfile.bin

-- the USB device: the DWC2 gadget behind the USB-C socket, 2207:0019
  not up: no USB device mode (QEMU has no device-mode DWC2)
  [ok] the sample pool, on the heap: 64 blocks

-- the churn: 8 rounds of 4 producers (static, stack, new, pool) and one consumer
  round 0: 256 samples as the reference, max 9975 (id 188); 0 misplaced; heap back, pool empty; cores 0123
  round 1: 256 samples as the reference, max 9976 (id 159); 0 misplaced; heap back, pool empty; cores 0123
  round 2: 256 samples as the reference, max 9904 (id 211); 0 misplaced; heap back, pool empty; cores 0123
  round 3: 256 samples as the reference, max 9967 (id 2); 0 misplaced; heap back, pool empty; cores 0123
  round 4: 256 samples as the reference, max 9926 (id 211); 0 misplaced; heap back, pool empty; cores 0123
  round 5: 256 samples as the reference, max 9929 (id 18); 0 misplaced; heap back, pool empty; cores 0123
  round 6: 256 samples as the reference, max 9939 (id 243); 0 misplaced; heap back, pool empty; cores 0123
  round 7: 256 samples as the reference, max 9974 (id 57); 0 misplaced; heap back, pool empty; cores 0123
  [ok] every round's result was the reference's (8 of 8)
  [ok] every sample lay where its source says
  [ok] after every round the heap was back and the pool empty
  [ok] 40 threads created and destroyed
  [ok] the producers ran on all 4 cores

-- the card read back
  the churn: 8 rounds, 8 as the reference, 8 clean, 0 misplaced, 40 threads
  heap: 25904 B before the pool and the rounds, 25904 B at the end
  [ok] the heap is back to its level
RESULT: PASS (the capstone: rounds, regions, pool, queues; no SD card, no USB device under QEMU; four CPUs)
```
