# Lesson 21 — Network: one owner, many clients

A TCP service on the board's Ethernet, with its clients on a PC. It needs lessons
11 (queues), 12 (pools) and 16 (one owner for a device).

## 1. Theory

### A library without locks

The TCP/IP stack here is lwIP, built without an operating system (`NO_SYS`). It
has no locks: if two threads call it at the same time, its lists break. A mutex
around every call would work, but then a thread that computes for a long time
while holding it stops the network, and with it every other client.

The other way is the one of lesson 16: **one thread owns the device**. Only the
owner calls the driver and lwIP, and only the owner touches a connection. The
other threads exchange messages with it.

### Two things to wait for

The owner waits for answers from the workers and for frames from the wire. The
Ethernet driver of this board is polled: it raises no interrupt, so somebody has
to look every few milliseconds. The owner therefore waits for an answer _until
the time of the next look_:

```cpp
next += poll_ticks;
while (g_replies.receive_until (&r, next) == result::ok)
  answer (r);
wire_poll ();
```

With a relative timeout, each answer would start the wait again, and a steady
flow of answers would keep the owner away from the wire. The absolute deadline
(`receive_until ()`, µOS++ 8.1) does not move.

### A connection may be gone

Between a request and its answer the client can disappear, and its place can be
given to another. A message with a pointer to the connection would then answer
the wrong client. So a message names a connection by its slot **and a serial
number** that is never used twice, and the owner drops an answer whose serial no
longer matches.

### Limits

A service has to say what happens when there is too much of something:

- **connections** come from a pool; when it is empty the next one is refused;
- **requests**: one per connection at a time, and a queue with a place for each,
  so the owner never waits for a worker;
- **silence**: a client that says nothing for 2 s is closed, or it would keep its
  place for ever.

TCP carries bytes, not messages: a request may arrive in two pieces, so the owner
collects its 8 bytes before it acts.

## 2. In µOS++

- `message_queue_inclusive`, `try_send ()` and `receive_until ()` (lesson 11);
  `memory_pool_inclusive`, `try_alloc ()` (lesson 12).
- The driver and the lwIP glue are the board's, unchanged:
  `rtos/tests/platforms/aarch64-rpi4b/net/`; lwIP itself is in
  `rtos/tests/third_party/lwip/`.

## 3. The lesson

`app/network.cpp` is the whole lesson; `1cpu/` and `4cpu/` only build it for one
or four CPUs.

- **`owner`** (`above_normal`, 32 KB of stack) brings the link up, gets an address
  by DHCP and listens on port 7021. It then runs the loop above and closes the
  silent connections.
- **Three `worker`s** (`normal`) take a request, a seed and a count of 1 to 64,
  build that many samples on their stack, sort them, and send back the checksum,
  the maximum and its id.
- **`host/tutor_net_host.py`**, on the PC, opens four connections at the same time
  with 25 requests each, some of them sent in two pieces, and a fifth that stays
  silent. It computes every answer itself and compares.

With four CPUs the owner runs on core 1 and the workers on cores 2, 3 and 0. With
one, the owner's priority keeps the network going while the workers compute.

Under QEMU there is no Ethernet controller: the owner plays the clients itself,
and checks the answers against `reference ()`. The queues, the pool, the workers
and the silent client are the same.

### Files in the build

`app/network.cpp`, this lesson's `main.cpp`, `tutor/common/tutor.cpp`, the board,
the port and the kernel as in lesson 01; the network of section 2.

## 4. The test

PASS when, in both versions:

- (board) the link came up and DHCP gave an address, and clients came within 60 s;
- all 100 requests were answered, each computed once; none was against the
  protocol, refused, or lost;
- the silent client was closed;
- (QEMU) every answer equals the reference; on the board the PC checks them;
- every connection is back in the pool, and the heap at its level;
- (4 CPUs) cores 1–3 joined, and each thread ran on its core.

## 5. Running it

The Pi's cable goes to a network with DHCP that the PC can reach. From
`rtos/tests`, with the configuration set up and built:

```sh
platforms/aarch64-rpi4b/tests/tutor/21-network/run.sh 1cpu
platforms/aarch64-rpi4b/tests/tutor/21-network/run.sh 4cpu
```

The script starts the board test, reads the address the board reports to the test
runner (it does not open the serial port), and runs the client. Started by CTest
alone, the board test waits for a client for 60 s and then fails.

For a fixed address, configure with `-D ETH_TEST_STATIC_IP=a.b.c.d/len`.

## 6. Results

On the board, 2026-12-31, debug build: both versions PASS. In each run the PC
found 100 of 100 answers right and the silent connection closed after 2.0 s. The
round trip was 1.8 ms at the median; the longest was 2.4 ms with one CPU and
2.2 ms with four. The owner looks at the wire every 2 ms, which is most of that
time: more cores do not make this service faster, because it hardly computes.
