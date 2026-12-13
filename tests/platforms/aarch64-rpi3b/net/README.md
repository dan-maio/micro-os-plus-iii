# Raspberry Pi 3 B Ethernet: a USB host, the LAN9514 driver, lwIP and the two tests

The Pi 3 B's Ethernet is not in the SoC. It is the SMSC LAN9514: a USB 2.0 hub
whose port 1 is its own 10/100 Ethernet controller (USB `0424:ec00`, PHY
inside), hard-wired to the BCM2837's only USB controller, the DWC2 core. The
board's four USB-A sockets are the hub's ports 2 to 5. So the network needs a
USB host first, and the DWC2 can never be a gadget on this board (which is why
`usb_test` has no hardware case here).

The upper half is the Raspberry Pi 4 B's (`../../aarch64-rpi4b/net/`): the
LAN9514 driver offers the GENET driver's interface, so the lwIP glue, the
scripted bring-up and both tests are shared almost unchanged.

| Part | Where | What it is |
|---|---|---|
| USB host | `src/usb_host.hpp`, `src/usb_host.cpp` | a small polled host for the DWC2 core: enumeration, one hub, control and bulk transfers |
| LAN9514 driver | `src/lan.hpp`, `src/lan.cpp` | the Ethernet controller behind the hub, with the GENET driver's interface |
| lwIP glue | `src/net.hpp`, `src/net.cpp` | interface `en0`, DHCP client, ping, TCP echo server on port 7 (the Pi 4 B's) |
| Bring-up and SD saver | `src/eth_app.hpp`, `src/eth_app.cpp` | the scripted bring-up both tests share, and the thread that owns the SD card (the Pi 4 B's, with the LAN9514's messages) |
| Board services | `src/platform.hpp`, `src/platform.cpp` | time from the ARM generic timer, delays, `kprintf` (the Zero 2 W's) |
| lwIP configuration | `src/lwipopts.h`, `src/arch/cc.h` | raw API, no OS layer (`NO_SYS=1`), IPv4, ARP, DHCP, DNS, ICMP, UDP, TCP |
| Start-up | `src/eth_startup.hpp` | the µOS++ start-up of the board's tests, included once per test |
| lwIP 2.2.1 | `../../../third_party/lwip/` | unmodified sources, BSD licence in `COPYING` |
| Tests | `../tests/eth-net/`, `../tests/eth-tcp-server/` | see below |

Nothing here is compiled into the other tests: `../tests/tests.cmake` builds
these sources into the INTERFACE library `aarch64-rpi3b-eth`, which only the
two Ethernet tests link. The folder is this platform's own: the board's other
sources are the Zero 2 W's (`UOS_BOARD_SRC_DIR`), which has no Ethernet.

## The USB host

Written from the DWC2 programming model (the Synopsys OTG core, as in ST's
BSD-licensed USB host code) and chapter 11 of the USB 2.0 specification.

- **Host mode, buffer DMA.** The core is reset, forced into host mode (UTMI+
  8-bit PHY, turnaround 9) and given Linux's FIFO sizes for this core. Every
  buffer handed to it is 64-byte aligned, cleaned before the core reads it and
  invalidated before the CPU reads what the core wrote, and given through the
  VideoCore's uncached bus alias (`| 0xC0000000`), as the bcm283x gadget driver
  does.
- **Polled, no interrupts.** A transfer is started on a channel and its end
  read from the channel's interrupt register. In buffer DMA mode the core
  retries NAKed bulk and control transactions by itself.
- **Two channels.** Channel 0 carries the control transfers and the bulk OUT
  frames, one at a time; channel 1 stays armed on the Ethernet's bulk IN
  endpoint, so received frames wait in the core while the CPU does other work.
- **Enumeration.** The root port is powered and reset; the device on it (the
  LAN9514's hub) becomes address 1. A hub gets its ports powered and reset,
  and the high-speed devices on them are enumerated from address 2 up.
  Full- and low-speed devices behind the hub are skipped: they need split
  transactions, which this host does not do.

## The LAN9514 driver

From the SMSC LAN9514 datasheet.

- **Registers** through vendor control requests (`0xA0` write, `0xA1` read,
  four bytes, little-endian); the PHY through the MII registers (address 1).
- **Bring-up:** lite reset, PHY reset, the MAC address, bulk IN set to answer
  NAK while empty (one frame per transfer), the speed/link/duplex LEDs, the
  PHY reset and auto-negotiation of 10/100 with pause, then the transmitter
  and the receiver.
- **MAC address** from the firmware (mailbox property tag `0x00010003`), else
  a locally administered one (`02:52:50:49:33:42`). Reading it needs the
  bcm2837 mailbox fix of `micro-os-plus-iii-devices-bcm283x` `b23ac6f`: before
  it, the USB power-on call left a late reply in the mailbox and the MAC query
  took it for its own.
- **Frames.** Transmit: two command words (length, first and last segment) in
  front of the frame. Receive: one status word (length with the FCS, error
  summary) in front of each frame, padded to four bytes; several frames in one
  transfer are handled.
- **Link** from the PHY's status register, four times a second; the MAC's
  duplex and flow control are set when the link comes up.
- **Loopback self-test** (`lan::loopback_test()`), in the MAC or the PHY, used
  when the link stays down.

## The threads

As on the Pi 4 B:

| Thread | Priority | Stack | Role |
|---|---|---|---|
| `net` | above normal | 32 KiB | owns the USB host, the controller and lwIP; runs the bring-up, the pings and the server; polls every 2 ms |
| `sd` | normal | 64 KiB | owns the SD card and FatFs; saves a file when asked |
| `os_main` | normal | 32 KiB | starts both, waits for the verdict, prints `RESULT:` |

## The tests

### `eth-net`

The USB host and the controller, link, address, ping, and a log on the SD
card. PASS when the LAN9514 and its PHY answer, the link comes up, the
interface gets an address, the gateway answers at least one of four ICMP
echoes, and the run's log is written to `tests/ETHNET.LOG` and read back
unchanged.

### `eth-tcp-server`

The same bring-up, then the RFC 862 echo server on port 7. When the client
closes, the stream is written to `tests/ETHRX.BIN`, read back, and its size
and CRC-32 printed. Without a client within `ETH_TCP_WAIT_S` seconds the test
fails. The client is `../tests/eth-tcp-server/eth-tcp-host.py <address>`.

The board prints its address on the UART only. Without a console, find it by
its MAC (`b8:27:eb:…`) with a ping sweep and `ip neigh`, once the test has
started (about 15 s after the reset).

### Options

At configure time (`-D NAME=value`), as on the Pi 4 B: `ETH_TEST_STATIC_IP`,
`ETH_TEST_GATEWAY`, `ETH_TEST_PEER`, `ETH_TCP_WAIT_S` (60).

### What a failure says

| Text | Meaning |
|---|---|
| `no LAN9514 Ethernet on USB (ID_REV …, PHY id …)` | the USB host did not come up, found no `0424:ec00`, or the controller or its PHY did not answer; the UART has the USB state and the devices found |
| `no Ethernet link; first: BMSR … ANAR … LPA … SPC …; second: …` | no link after 7 s, nor 8 s more after restarting auto-negotiation |
| `no DHCP lease; link … Mbit/s, rx … frames, tx … frames` | the link is up but no address arrived in 20 s |
| `the gateway did not answer` | address obtained, no ICMP echo reply |
| `no TCP client connected` | `eth-tcp-server` waited and nobody sent data |

### QEMU

QEMU's `raspi3b` has the DWC2 host but no LAN9514. `eth-net-qemu` brings the
USB host up, enumerates what QEMU was given and prints it, then reports
`RESULT: SKIP`; `eth-tcp-server-qemu` reports `SKIP` at once. Run by hand with
`-device usb-kbd` added, `eth-net-qemu.bin` shows QEMU's own 8-port hub
(`0409:55aa`) enumerated, its port powered and reset, and the full-speed
keyboard behind it skipped.

## Running

```sh
cd rtos/tests
C=aarch64-rpi3b-cmake-gcc-debug
cd build/$C
PROBE=olimex PATH=$PWD/xpacks/.bin:$PATH ctest -V -R '^aarch64-rpi3b-eth-net-hwd$'
PROBE=olimex PATH=$PWD/xpacks/.bin:$PATH ctest -V -R '^aarch64-rpi3b-eth-tcp-server-hwd$'
```

## Verified

2026-12-13, Raspberry Pi 3 B on a home router with DHCP, debug configuration,
Olimex ARM-USB-OCD (`PROBE=olimex`), through CTest:

| Case | Result |
|---|---|
| `eth-net` | PASS: link, DHCP lease, gateway ping, `tests/ETHNET.LOG` verified (11 to 13 s) |
| `eth-tcp-server` | PASS: 256 KiB from `eth-tcp-host.py`, echo identical (CRC-32 `15aff1b5`), 3 to 5.5 Mbit/s each way, `tests/ETHRX.BIN` verified |
| MAC address | the firmware's (`b8:27:eb:…`), read from the board's RAM through OpenOCD |
| the whole hardware set | 17 of 17 |
| `-qemu` images | USB host up, `RESULT: SKIP`, passed |

Not verified: the AArch32 port (not written yet), the release configuration,
a static address, the loopback self-test, a link at 10 Mbit/s, and the board's
own UART output (no console was read; the verdicts come through
semihosting).
