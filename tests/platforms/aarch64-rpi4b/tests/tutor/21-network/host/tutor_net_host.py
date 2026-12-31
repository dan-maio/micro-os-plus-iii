#!/usr/bin/env python3
"""The client of lesson 21: four connections of 25 requests each at the same
time, and one that says nothing and must be closed by the board.

    tutor_net_host.py ADDRESS[:PORT]

Every answer is compared with one computed here, independently of the board.
"""
import socket
import struct
import sys
import threading
import time

CLIENTS, REQUESTS, MAX_SAMPLES = 4, 25, 64
U32 = 0xFFFFFFFF


def generate(seed, i):
    x = seed ^ ((i * 0x9E3779B9) & U32)
    for _ in range(3):
        x = (x * 1664525 + 1013904223) & U32
    return (x >> 16) % 10000


def expected(seed, n):
    order = sorted((generate(seed, i), i) for i in range(n))
    c = 2166136261
    for value, ident in order:
        c = ((c ^ ident) * 16777619) & U32
        c = ((c ^ value) * 16777619) & U32
    top = order[-1][0]
    return struct.pack("!4I", seed, c, top, min(i for v, i in order if v == top))


def receive(sock, size):
    data = b""
    while len(data) < size:
        piece = sock.recv(size - len(data))
        if not piece:
            raise ConnectionError("closed by the board")
        data += piece
    return data


def connect(address):
    # The board may still be handing its address to the runner.
    end = time.monotonic() + 30
    while True:
        try:
            sock = socket.create_connection(address, timeout=5)
            sock.settimeout(15)
            sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            return sock
        except OSError:
            if time.monotonic() > end:
                raise
            time.sleep(0.5)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    host, _, port = sys.argv[1].partition(":")
    address = (host, int(port or 7021))
    good, times, problems = [], [], []

    def client(k):
        try:
            with connect(address) as sock:
                for r in range(REQUESTS):
                    seed, n = 100000 * (k + 1) + r, 1 + (k * 17 + r * 5) % MAX_SAMPLES
                    message = struct.pack("!2I", seed, n)
                    start = time.monotonic()
                    # Some requests in two pieces: TCP is a stream of bytes.
                    if r % 5 == 0:
                        sock.sendall(message[:3])
                        time.sleep(0.01)
                        message = message[3:]
                        start = time.monotonic()
                    sock.sendall(message)
                    answer = receive(sock, 16)
                    times.append(time.monotonic() - start)
                    if answer != expected(seed, n):
                        problems.append(f"client {k}, request {r}: wrong answer")
                    else:
                        good.append(r)
        except OSError as e:
            problems.append(f"client {k}: {e}")

    def silent():
        try:
            with connect(address) as sock:
                start = time.monotonic()
                if sock.recv(1) == b"":
                    print(f"the silent connection was closed after {time.monotonic() - start:.1f} s")
                else:
                    problems.append("silent: data nobody asked for")
        except OSError as e:
            problems.append(f"silent: {e}")

    threads = [threading.Thread(target=client, args=(k,)) for k in range(CLIENTS)]
    threads.append(threading.Thread(target=silent))
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    for p in problems:
        print("  " + p)
    if times:
        times.sort()
        print(f"{len(good)} of {CLIENTS * REQUESTS} answers right; "
              f"round trip median {times[len(times) // 2] * 1000:.1f} ms, longest {times[-1] * 1000:.1f} ms")
    ok = not problems and len(good) == CLIENTS * REQUESTS
    print("host: PASS" if ok else "host: FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
