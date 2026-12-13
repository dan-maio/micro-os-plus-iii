#!/usr/bin/env python3
"""
wifi-host.py -- the PC side of the WeAct ESP32-C6-A Wi-Fi tests.

The board runs the Wi-Fi tests (tests/wifi-*); this script tests them from
the PC. The main command moves data between the PC and the board:

  exchange           data exchange, PC <-> board, over the board's echo
                     service (TCP and UDP, port 5000; the board's test
                     `wifi-echo`). The board takes its address by DHCP from
                     the access point, so it is found by its beacon, or by
                     its MAC (--mac) in the neighbour table after a ping of
                     the PC's /24 (should a firewall drop the broadcast), or
                     given (--board IP); then
                       TCP: --tcp-blocks blocks of random content and random
                            size (1 .. --max-block bytes) sent and read back;
                            every byte compared, CRC-32 of the whole stream
                            on both sides, throughput (KiB/s) measured;
                       UDP: --udp-count numbered datagrams (random payload,
                            sequence number and CRC-32 in a header) sent one
                            at a time and read back; content, order and
                            losses counted; round-trip times reported.
                     PASS: every TCP byte back intact and UDP loss at most
                     --max-loss percent. Then a text message to the board
                     (--message, default "hello!"; UDP 5002, "ESP32C6-MSG
                     ip=<PC's address> <text>", answered "ESP32C6-MSG-OK
                     <length>"). The board pings the PC at that address 5
                     times and prints the message and the ping results on
                     its UART log at the end of its test. Then the report to
                     the board
                     (UDP 5002, "ESP32C6-DONE <verdict> tcp=<bytes>
                     udp_sent=<n> udp_back=<m>"), which checks it against
                     its own counts and answers "ESP32C6-ACK <verdict> ...";
                     the board's verdict is part of this one (--no-report:
                     skip, e.g. against an older board image).

The other commands, per stage:

  scan-check LOG     stage 1 (wifi-scan): read the board's scan table from a
                     test log (CTest -V output or a saved console log) and
                     check it: at least --min access points, plausible RSSI
                     (-100..0 dBm), channels 1..14, BSSIDs unique, and the
                     expected network (--ssid, default WIFI_SSID from
                     tests/wifi-scan/wifi-credentials.h) present. When the PC
                     has a Wi-Fi interface, its own scan (nmcli) is compared:
                     the networks both see, by BSSID.

  run-scan           build nothing, run the board's wifi-scan test through
                     CTest (--build DIR) and scan-check its output.

  beacon             stages 2-3: wait for the board's UDP beacon on port 5001,
                     "ESP32C6-WIFI <ip> <port>" (the convention of the
                     MangoPi / VisionFive 2 Wi-Fi tests), print the board's
                     address. Exit 0 when heard within --timeout.

  find               look for the board on the LAN without a beacon: ping
                     the local /24 once, then find the board's MAC (--mac,
                     default the eFuse MAC printed by wifi-scan) in the
                     neighbour table.

  echo               stage 3: UDP and TCP echo server (--port, default 5000)
                     for the board's traffic test. Every datagram / line is
                     sent back unchanged; exit 0 after --count round trips
                     (0: run until --timeout). Usable as the harness's
                     HOST_COMMAND (uos-hwd-host.py starts it beside the
                     board's OpenOCD session).

Never opens a serial port (the board's console reaches the PC through
OpenOCD semihosting). Standard library only.

Examples:
    scripts/wifi-host.py exchange                 # find by beacon, test
    scripts/wifi-host.py exchange --board 192.168.2.57 --tcp-blocks 500
    scripts/wifi-host.py run-scan
    scripts/wifi-host.py scan-check /tmp/wifi-scan.log --ssid MyNetwork
    scripts/wifi-host.py beacon --timeout 60
    scripts/wifi-host.py echo --count 20 --timeout 120

Copyright (c) 2026 Dan. MIT license.
"""

import argparse
import ipaddress
import re
import shutil
import socket
import subprocess
import sys
import os
import struct
import threading
import time
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parent
CREDENTIALS = REPO / "tests" / "wifi-scan" / "wifi-credentials.h"
DEFAULT_BUILD = (REPO.parent / "micro-os-plus-iii" / "tests" / "build"
                 / "riscv-esp32c6-weact-cmake-gcc-debug")
BEACON_PORT = 5001
CONTROL_PORT = 5002
BEACON_NAME = "ESP32C6-WIFI"

# One row of the board's table (wifi-idf.c):
#   "  <ssid, 32 wide> <rssi> <ch> aa:bb:cc:dd:ee:ff <auth>"
ROW = re.compile(
    r"^(?:\d+: )?  (?P<ssid>.{32}) +(?P<rssi>-?\d+) +(?P<ch>\d+) "
    r"(?P<bssid>(?:[0-9a-f]{2}:){5}[0-9a-f]{2}) (?P<auth>\S+)\s*$")
COUNT = re.compile(r"wifi: (\d+) access points")
MAC = re.compile(r"wifi: station MAC ((?:[0-9a-f]{2}:){5}[0-9a-f]{2})")


def default_ssid():
    """WIFI_SSID from the git-ignored credentials file, if there is one.
    (Only the SSID is read; the password is never used here.)"""
    try:
        m = re.search(r'#define\s+WIFI_SSID\s+"([^"]*)"',
                      CREDENTIALS.read_text())
        return m.group(1) if m else ""
    except OSError:
        return ""


def parse_scan(text):
    aps = []
    for line in text.splitlines():
        m = ROW.match(line)
        if m:
            aps.append({
                "ssid": m.group("ssid").rstrip(),
                "rssi": int(m.group("rssi")),
                "ch": int(m.group("ch")),
                "bssid": m.group("bssid"),
                "auth": m.group("auth"),
            })
    m = COUNT.search(text)
    total = int(m.group(1)) if m else None
    m = MAC.search(text)
    mac = m.group(1) if m else None
    return aps, total, mac


def host_scan():
    """The PC's own view (nmcli), {bssid: (ssid, signal%)}; {} without a
    Wi-Fi interface."""
    if not shutil.which("nmcli"):
        return None
    devs = subprocess.run(["nmcli", "-t", "-f", "TYPE", "dev"],
                          capture_output=True, text=True).stdout
    if "wifi" not in devs.split():
        return None
    out = subprocess.run(
        ["nmcli", "-t", "-e", "yes", "-f", "BSSID,SSID,SIGNAL", "dev", "wifi",
         "list", "--rescan", "yes"], capture_output=True, text=True).stdout
    seen = {}
    for line in out.splitlines():
        parts = re.split(r"(?<!\\):", line)
        if len(parts) >= 8:
            bssid = ":".join(parts[0:6]).replace("\\", "").lower()
            seen[bssid] = (parts[6].replace("\\:", ":"), parts[7])
    return seen


def scan_check(text, ssid, minimum):
    aps, total, mac = parse_scan(text)
    ok = True

    def bad(msg):
        nonlocal ok
        ok = False
        print(f"FAIL: {msg}")

    if mac:
        print(f"board MAC          : {mac}")
    print(f"access points      : {len(aps)} listed"
          + (f", {total} reported" if total is not None else ""))
    if len(aps) < minimum:
        bad(f"fewer than {minimum} access points")
    for ap in aps:
        name = ap["ssid"] or "(hidden)"
        if not -100 <= ap["rssi"] <= 0:
            bad(f"{name}: RSSI {ap['rssi']} dBm out of -100..0")
        if not 1 <= ap["ch"] <= 14:
            bad(f"{name}: channel {ap['ch']} out of 1..14")
    bssids = [ap["bssid"] for ap in aps]
    if len(set(bssids)) != len(bssids):
        bad("a BSSID is listed twice")
    if ssid:
        mine = [ap for ap in aps if ap["ssid"] == ssid]
        if mine:
            best = max(mine, key=lambda a: a["rssi"])
            print(f"'{ssid}'{'':{max(0, 17 - len(ssid))}}: seen, "
                  f"{best['rssi']} dBm, channel {best['ch']}, {best['auth']}")
        else:
            bad(f"'{ssid}' not in the scan")

    host = host_scan()
    if host is None:
        print("PC scan            : no Wi-Fi interface on the PC, skipped")
    else:
        both = [ap for ap in aps if ap["bssid"] in host]
        print(f"PC scan            : {len(host)} networks, "
              f"{len(both)} also seen by the board")
        for ap in both:
            print(f"  {ap['bssid']} {ap['ssid'] or '(hidden)':32} "
                  f"board {ap['rssi']} dBm, PC {host[ap['bssid']][1]}%")

    print("RESULT:", "PASS" if ok else "FAIL", "(wifi-host scan-check)")
    return 0 if ok else 1


def cmd_scan_check(args):
    text = Path(args.log).read_text(errors="replace")
    return scan_check(text, args.ssid, args.min)


def cmd_run_scan(args):
    ctest = shutil.which("ctest") or str(
        Path.home() / ".local/xPacks/@xpack-dev-tools/cmake/3.26.5-1.1"
        "/.content/bin/ctest")
    print(f"running wifi-scan on the board ({args.build})...")
    r = subprocess.run([ctest, "-V", "-R", "wifi-scan", "--timeout", "240"],
                       cwd=args.build, capture_output=True, text=True)
    text = r.stdout + r.stderr
    if args.save:
        Path(args.save).write_text(text)
    board = "PASS" if "RESULT: PASS (wifi-scan)" in text else "FAIL"
    print(f"board verdict      : {board}")
    rc = scan_check(text, args.ssid, args.min)
    return 0 if board == "PASS" and rc == 0 else 1


def cmd_beacon(args):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("", BEACON_PORT))
    s.settimeout(1.0)
    end = time.monotonic() + args.timeout
    print(f"listening for '{BEACON_NAME} <ip> <port>' on UDP {BEACON_PORT}"
          f" for {args.timeout} s...")
    while time.monotonic() < end:
        try:
            data, src = s.recvfrom(256)
        except socket.timeout:
            continue
        words = data.decode(errors="replace").split()
        if len(words) >= 3 and words[0] == BEACON_NAME:
            print(f"board              : {words[1]} (port {words[2]}), "
                  f"beacon from {src[0]}")
            print("RESULT: PASS (wifi-host beacon)")
            return 0
    print("RESULT: FAIL (wifi-host beacon: none heard)")
    return 1


def wait_beacon(timeout):
    """The board's address from its beacon, or None."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("", BEACON_PORT))
    s.settimeout(1.0)
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        try:
            data, src = s.recvfrom(256)
        except socket.timeout:
            continue
        words = data.decode(errors="replace").split()
        if len(words) >= 3 and words[0] == BEACON_NAME:
            return words[1], int(words[2])
    return None


def probe_mac(mac):
    """Ping the PC's /24 networks once, then the board's address from the
    neighbour table by its MAC, or None. Needs no inbound firewall rule
    (the replies are to the PC's own requests)."""
    mac = mac.lower()
    answered = set()
    for iface in local_networks():
        net = ipaddress.ip_network(f"{iface.ip}/24", strict=False)
        procs = {str(h): subprocess.Popen(["ping", "-c", "1", "-W", "1",
                                           str(h)],
                                          stdout=subprocess.DEVNULL,
                                          stderr=subprocess.DEVNULL)
                 for h in net.hosts() if h != iface.ip}
        for ip, p in procs.items():
            if p.wait() == 0:
                answered.add(ip)
    neigh = subprocess.run(["ip", "neigh"], capture_output=True,
                           text=True).stdout
    for line in neigh.splitlines():
        words = line.split()
        # Only an address that answered now: an old entry can still carry
        # the MAC from an earlier run.
        if words and mac in line.lower() and words[0] in answered:
            return words[0]
    return None


def wait_board(timeout, mac, port):
    """The board's (address, echo port, how found), by its beacon or, when
    the PC's firewall drops the broadcast, by its MAC; or None."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("", BEACON_PORT))
    s.settimeout(1.0)
    end = time.monotonic() + timeout
    next_probe = time.monotonic() + 5
    try:
        while time.monotonic() < end:
            try:
                data, src = s.recvfrom(256)
                words = data.decode(errors="replace").split()
                if len(words) >= 3 and words[0] == BEACON_NAME:
                    return words[1], int(words[2]), f"beacon from {src[0]}"
            except socket.timeout:
                pass
            if mac and time.monotonic() >= next_probe:
                ip = probe_mac(mac)
                if ip:
                    return ip, port, f"MAC {mac} (no beacon heard)"
                next_probe = time.monotonic() + 5
    finally:
        s.close()
    return None


def tcp_exchange(host, port, blocks, max_block, rng):
    """Random blocks to the board's TCP echo, each read back and compared.
    Returns (ok, bytes, seconds, crc)."""
    sent_crc = 0
    back_crc = 0
    total = 0
    with socket.create_connection((host, port), timeout=10) as s:
        s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        t0 = time.monotonic()
        for i in range(blocks):
            n = rng.randint(1, max_block)
            block = os.urandom(n)
            sent_crc = zlib.crc32(block, sent_crc)
            s.sendall(block)
            got = bytearray()
            while len(got) < n:
                chunk = s.recv(n - len(got))
                if not chunk:
                    print(f"FAIL: TCP closed by the board in block {i} "
                          f"({len(got)}/{n} bytes back)")
                    return False, total, time.monotonic() - t0, sent_crc
                got += chunk
            back_crc = zlib.crc32(got, back_crc)
            if got != block:
                where = next(k for k in range(n) if got[k] != block[k])
                print(f"FAIL: TCP block {i} ({n} bytes) differs at byte "
                      f"{where}: sent 0x{block[where]:02x}, "
                      f"got 0x{got[where]:02x}")
                return False, total, time.monotonic() - t0, sent_crc
            total += n
        dt = time.monotonic() - t0
    return back_crc == sent_crc, total, dt, sent_crc


def udp_exchange(host, port, count, max_payload, rng):
    """Numbered datagrams to the board's UDP echo. Returns (lost, bad,
    out_of_order, rtts)."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(1.0)
    lost = bad = order = 0
    rtts = []
    last = -1
    for seq in range(count):
        payload = os.urandom(rng.randint(1, max_payload))
        dgram = struct.pack("<II", seq, zlib.crc32(payload)) + payload
        t0 = time.monotonic()
        s.sendto(dgram, (host, port))
        try:
            back, _ = s.recvfrom(4096)
        except socket.timeout:
            lost += 1
            continue
        rtts.append((time.monotonic() - t0) * 1000)
        if back != dgram:
            bad += 1
            continue
        rseq = struct.unpack_from("<I", back)[0]
        if rseq < last:
            order += 1
        last = rseq
    s.close()
    return lost, bad, order, rtts


def cmd_exchange(args):
    import random
    rng = random.Random(args.seed)
    host, port = args.board, args.port
    if host is None:
        print(f"waiting up to {args.timeout:.0f} s for the board: its beacon "
              f"(UDP {BEACON_PORT}) or its MAC {args.mac} on the LAN...")
        found = wait_board(args.timeout, args.mac, args.port)
        if found is None:
            print("RESULT: FAIL (wifi-host exchange: board not found; "
                  "give --board IP)")
            return 1
        host, port, how = found
        print(f"board found by     : {how}")
    print(f"board              : {host}, echo port {port}")
    ok = True

    if args.tcp_blocks:
        tok, nbytes, dt, crc = tcp_exchange(host, port, args.tcp_blocks,
                                            args.max_block, rng)
        rate = nbytes / dt / 1024 if dt > 0 else 0
        print(f"TCP                : {args.tcp_blocks} blocks, {nbytes} "
              f"bytes there and back in {dt:.2f} s, {rate:.1f} KiB/s each "
              f"way, CRC-32 0x{crc:08x} "
              + ("matches" if tok else "MISMATCH"))
        ok &= tok

    if args.udp_count:
        lost, bad, order, rtts = udp_exchange(host, port, args.udp_count,
                                              args.max_datagram, rng)
        loss = 100.0 * lost / args.udp_count
        line = (f"UDP                : {args.udp_count} datagrams, "
                f"{lost} lost ({loss:.1f} %), {bad} corrupted, "
                f"{order} out of order")
        if rtts:
            rtts.sort()
            line += (f"; RTT min {rtts[0]:.1f} / median "
                     f"{rtts[len(rtts) // 2]:.1f} / max {rtts[-1]:.1f} ms")
        print(line)
        if bad or loss > args.max_loss:
            ok = False

    if args.message:
        me = args.host_ip or local_address_to(host)
        mok = message_to_board(host, args.message, me)
        print(f"message to board   : \"{args.message}\", PC address {me} "
              "(the board pings it) "
              + ("delivered" if mok else "NOT delivered"))
        ok &= mok

    if args.report:
        tcp_bytes = nbytes if args.tcp_blocks else 0
        udp_back = (args.udp_count - lost) if args.udp_count else 0
        ack = report_to_board(host, "PASS" if ok else "FAIL", tcp_bytes,
                              args.udp_count, udp_back)
        if ack is None:
            print("FAIL: no answer from the board to the report "
                  f"(UDP {CONTROL_PORT})")
            ok = False
        else:
            print(f"board's check      : {ack}")
            ok &= ack.split()[1:2] == ["PASS"]

    print("RESULT:", "PASS" if ok else "FAIL", "(wifi-host exchange)")
    return 0 if ok else 1


def local_address_to(host):
    """The PC's own address on the route to `host` (no packet is sent)."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect((host, CONTROL_PORT))
        return s.getsockname()[0]
    finally:
        s.close()


def message_to_board(host, text, my_ip, tries=10):
    """A text message to the board's control port, with the PC's address
    (the board pings it, and prints the message and the ping on its log at
    the end of the test). True when the board confirmed it, with the right
    length. Repeated: UDP."""
    data = text.encode()
    msg = f"ESP32C6-MSG ip={my_ip} ".encode() + data
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(0.5)
    try:
        for _ in range(tries):
            s.sendto(msg, (host, CONTROL_PORT))
            try:
                back, _src = s.recvfrom(256)
            except socket.timeout:
                continue
            words = back.decode(errors="replace").split()
            if words[:1] == ["ESP32C6-MSG-OK"]:
                return words[1:2] == [str(len(data))]
        return False
    finally:
        s.close()


def report_to_board(host, verdict, tcp_bytes, udp_sent, udp_back,
                    tries=10):
    """The PC's report to the board's control port; the board's answer
    ("ESP32C6-ACK ..."), or None. Repeated: UDP."""
    msg = (f"ESP32C6-DONE {verdict} tcp={tcp_bytes} udp_sent={udp_sent} "
           f"udp_back={udp_back}").encode()
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(0.5)
    try:
        for _ in range(tries):
            s.sendto(msg, (host, CONTROL_PORT))
            try:
                data, _src = s.recvfrom(256)
            except socket.timeout:
                continue
            text = data.decode(errors="replace").strip()
            if text.startswith("ESP32C6-ACK"):
                return text
        return None
    finally:
        s.close()


def local_networks():
    out = subprocess.run(["ip", "-4", "-o", "addr", "show", "scope",
                          "global"], capture_output=True, text=True).stdout
    nets = []
    for line in out.splitlines():
        m = re.search(r"inet (\S+)", line)
        if m:
            nets.append(ipaddress.ip_interface(m.group(1)))
    return nets


def cmd_find(args):
    mac = args.mac.lower()
    nets = local_networks()
    if not nets:
        print("FAIL: the PC has no IPv4 network")
        return 1
    for iface in nets:
        net = ipaddress.ip_network(f"{iface.ip}/24", strict=False)
        print(f"pinging {net} once to fill the neighbour table...")
        procs = [subprocess.Popen(["ping", "-c", "1", "-W", "1", str(h)],
                                  stdout=subprocess.DEVNULL,
                                  stderr=subprocess.DEVNULL)
                 for h in net.hosts()]
        for p in procs:
            p.wait()
    neigh = subprocess.run(["ip", "neigh"], capture_output=True,
                           text=True).stdout
    for line in neigh.splitlines():
        if mac in line.lower():
            ip = line.split()[0]
            print(f"board              : {ip} ({mac})")
            print("RESULT: PASS (wifi-host find)")
            return 0
    print(f"RESULT: FAIL (wifi-host find: {mac} not on the LAN)")
    return 1


def cmd_echo(args):
    done = threading.Event()
    count = [0]
    lock = threading.Lock()

    def counted():
        with lock:
            count[0] += 1
            if args.count and count[0] >= args.count:
                done.set()

    def udp():
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind(("", args.port))
        s.settimeout(0.5)
        while not done.is_set():
            try:
                data, src = s.recvfrom(2048)
            except socket.timeout:
                continue
            s.sendto(data, src)
            counted()

    def tcp_client(c):
        # Raw bytes back as they come (no framing): one recv = one count.
        with c:
            c.settimeout(0.5)
            while not done.is_set():
                try:
                    data = c.recv(4096)
                except socket.timeout:
                    continue
                if not data:
                    break
                c.sendall(data)
                counted()

    def tcp():
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind(("", args.port))
        s.listen(4)
        s.settimeout(0.5)
        while not done.is_set():
            try:
                c, src = s.accept()
            except socket.timeout:
                continue
            print(f"TCP connection from {src[0]}")
            threading.Thread(target=tcp_client, args=(c,), daemon=True).start()

    for fn in (udp, tcp):
        threading.Thread(target=fn, daemon=True).start()
    addrs = ", ".join(str(n.ip) for n in local_networks()) or "?"
    print(f"echo server on UDP and TCP port {args.port} ({addrs})"
          + (f", until {args.count} round trips" if args.count else ""))
    done.wait(args.timeout)
    done.set()
    print(f"round trips        : {count[0]}")
    ok = count[0] >= args.count if args.count else True
    print("RESULT:", "PASS" if ok else "FAIL", "(wifi-host echo)")
    return 0 if ok else 1


def main():
    p = argparse.ArgumentParser(
        description="PC side of the WeAct ESP32-C6-A Wi-Fi tests")
    sub = p.add_subparsers(dest="cmd", required=True)

    a = sub.add_parser("exchange",
                       help="data exchange with the board (TCP and UDP)")
    a.add_argument("--board", help="the board's IP (default: its beacon)")
    a.add_argument("--port", type=int, default=5000)
    a.add_argument("--timeout", type=float, default=60,
                   help="how long to wait for the beacon")
    a.add_argument("--tcp-blocks", type=int, default=200)
    a.add_argument("--max-block", type=int, default=1460)
    a.add_argument("--udp-count", type=int, default=200)
    a.add_argument("--max-datagram", type=int, default=1024)
    a.add_argument("--max-loss", type=float, default=2.0,
                   help="UDP loss allowed, percent")
    a.add_argument("--seed", type=int, default=None)
    a.add_argument("--mac", default="40:4c:ca:41:fa:40",
                   help="the board's station MAC, to find it without its "
                        "beacon (empty: beacon only)")
    a.add_argument("--message", default="hello!",
                   help="text the board prints on its log at the end "
                        "(empty: none; at most 63 bytes)")
    a.add_argument("--host-ip", default=None,
                   help="the PC's address sent with the message, for the "
                        "board's ping (default: the PC's address on the "
                        "route to the board)")
    a.add_argument("--no-report", dest="report", action="store_false",
                   help="do not send the report to the board at the end")
    a.set_defaults(fn=cmd_exchange)

    a = sub.add_parser("scan-check", help="check a wifi-scan log")
    a.add_argument("log")
    a.add_argument("--ssid", default=default_ssid())
    a.add_argument("--min", type=int, default=1)
    a.set_defaults(fn=cmd_scan_check)

    a = sub.add_parser("run-scan", help="run wifi-scan, then check it")
    a.add_argument("--build", default=str(DEFAULT_BUILD))
    a.add_argument("--ssid", default=default_ssid())
    a.add_argument("--min", type=int, default=1)
    a.add_argument("--save", help="keep the test's output in this file")
    a.set_defaults(fn=cmd_run_scan)

    a = sub.add_parser("beacon", help="wait for the board's UDP beacon")
    a.add_argument("--timeout", type=float, default=60)
    a.set_defaults(fn=cmd_beacon)

    a = sub.add_parser("find", help="find the board on the LAN by its MAC")
    a.add_argument("--mac", default="40:4c:ca:41:fa:40")
    a.set_defaults(fn=cmd_find)

    a = sub.add_parser("echo", help="UDP/TCP echo server for the board")
    a.add_argument("--port", type=int, default=5000)
    a.add_argument("--count", type=int, default=0)
    a.add_argument("--timeout", type=float, default=120)
    a.set_defaults(fn=cmd_echo)

    args = p.parse_args()
    return args.fn(args)


if __name__ == "__main__":
    sys.exit(main())
