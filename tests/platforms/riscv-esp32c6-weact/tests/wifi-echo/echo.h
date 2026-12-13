/*
 * echo.h -- wifi-echo: the board's TCP/IP services for the PC's test
 * (echo.c).
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

  struct uos_echo_result
  {
    // The board's own counts.
    uint32_t tcp_bytes;
    uint32_t tcp_connections;
    uint32_t udp_datagrams;
    uint32_t udp_bytes;
    uint32_t beacons;
    uint32_t elapsed_ms;
    // The PC's report.
    bool host_pass;
    uint32_t host_tcp_bytes;
    uint32_t host_udp_sent;
    uint32_t host_udp_back;
    // The PC's text message ("ESP32C6-MSG <text>"), for the log.
    char message[64];
    bool message_seen;
    // The PC's address, sent with the message ("ip=a.b.c.d"), network byte
    // order; 0 if none.
    uint32_t host_ip;
    // Both agree.
    bool pass;
  };

  // Serve the PC (echo, beacon) until its report arrives, at most
  // timeout_ms. `ip`: the board's address, network byte order. 1 the PC
  // reported (verdict in res->pass), 0 no report in time.
  int uos_echo_run (uint32_t ip, uint32_t timeout_ms,
                    struct uos_echo_result* res);

#define UOS_PING_MAX 8

  struct uos_ping_result
  {
    uint32_t target; // network byte order
    int count;       // requests sent
    int received;    // replies
    uint32_t bytes;  // ICMP payload per request
    int32_t rtt_us[UOS_PING_MAX]; // per request, -1 = no reply
    uint8_t ttl[UOS_PING_MAX];
    uint32_t min_us, avg_us, max_us;
  };

  // ICMP echo to `target` (network byte order): `count` requests (at most
  // UOS_PING_MAX), one a second, each waited for up to 1 s. Returns the
  // number of replies.
  int uos_ping (uint32_t target, int count, struct uos_ping_result* res);

#ifdef __cplusplus
}
#endif
