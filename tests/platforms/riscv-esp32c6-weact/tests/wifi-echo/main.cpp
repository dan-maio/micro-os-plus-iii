/*
 * wifi-echo -- WeAct ESP32-C6-A Wi-Fi, stage 3: TCP/IP with the PC.
 *
 * The board joins the network (WPA2-Personal, as wifi-scan), takes its
 * address by DHCP (lwIP on µOS++, wifi-lwip.c) and serves the PC's test,
 * scripts/wifi-host.py exchange (started by CTest beside this session):
 * a beacon to find the board, TCP and UDP echo, and the PC's report at the
 * end, cross-checked with the board's own counts (echo.c). The PC sends
 * its address with a text message ("hello!"); the board pings it 5 times
 * and prints the message and the ping results on the UART log at the end
 * (at least 4 replies needed).
 *
 * The network's name and password: tests/wifi-scan/wifi-credentials.h
 * (git-ignored; see wifi-credentials.h.example).
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <cmsis-plus/diag/trace.h>
#include <cmsis-plus/rtos/os.h>

#include <hw_result.hpp>
#include <uart.hpp>

#include <cstdio>

#include "echo.h"
#include "wifi-glue.h"

#if __has_include("wifi-credentials.h")
#include "wifi-credentials.h"
#endif

#if !defined(WIFI_SSID)
#define WIFI_SSID ""
#endif
#if !defined(WIFI_PASSWORD)
#define WIFI_PASSWORD ""
#endif

using namespace os;

namespace
{
  // The PC's message and the ping of the PC, for the UART log at the end.
  char g_message[64];
  bool g_message_seen;
  constexpr int ping_count = 5;
  constexpr int ping_needed = 4;
  uint32_t g_host_ip;
  uos_ping_result g_ping;
  bool g_pinged;

  void
  ip_text (uint32_t ip, char* out, std::size_t n)
  {
    // Network byte order: the first octet in the low byte.
    std::snprintf (out, n, "%u.%u.%u.%u", (unsigned)(ip & 0xFFu),
                   (unsigned)((ip >> 8) & 0xFFu),
                   (unsigned)((ip >> 16) & 0xFFu), (unsigned)(ip >> 24));
  }

  void
  print_ping ()
  {
    char line[128];
    char host[16];
    if (!g_message_seen || g_host_ip == 0)
      {
        uart::write ("wifi-echo: no PC address, no ping\n");
        return;
      }
    ip_text (g_host_ip, host, sizeof (host));
    std::snprintf (line, sizeof (line), "wifi-echo: PING %s: %u data bytes\n",
                   host, (unsigned)g_ping.bytes);
    uart::write (line);
    for (int i = 0; i < g_ping.count; i++)
      {
        const int32_t us = g_ping.rtt_us[i];
        if (us >= 0)
          {
            std::snprintf (line, sizeof (line),
                           "wifi-echo: %u bytes from %s: icmp_seq=%d ttl=%u "
                           "time=%u.%03u ms\n",
                           (unsigned)(g_ping.bytes + 8u), host, i + 1,
                           (unsigned)g_ping.ttl[i], (unsigned)(us / 1000),
                           (unsigned)(us % 1000));
          }
        else
          {
            std::snprintf (line, sizeof (line),
                           "wifi-echo: icmp_seq=%d no reply within 1 s\n",
                           i + 1);
          }
        uart::write (line);
      }
    const int lost = g_ping.count - g_ping.received;
    std::snprintf (line, sizeof (line),
                   "wifi-echo: --- %s ping: %d transmitted, %d received, "
                   "%d%% loss ---\n",
                   host, g_ping.count, g_ping.received,
                   g_ping.count > 0 ? lost * 100 / g_ping.count : 100);
    uart::write (line);
    if (g_ping.received > 0)
      {
        auto ms = [] (uint32_t us, char* out, std::size_t n) {
          std::snprintf (out, n, "%u.%03u", (unsigned)(us / 1000),
                         (unsigned)(us % 1000));
        };
        char a[16], b[16], c[16];
        ms (g_ping.min_us, a, sizeof (a));
        ms (g_ping.avg_us, b, sizeof (b));
        ms (g_ping.max_us, c, sizeof (c));
        std::snprintf (line, sizeof (line),
                       "wifi-echo: rtt min/avg/max = %s/%s/%s ms\n", a, b, c);
        uart::write (line);
      }
  }

  bool
  run ()
  {
    if (WIFI_SSID[0] == '\0')
      {
        trace::printf ("wifi-echo: no network configured "
                       "(tests/wifi-scan/wifi-credentials.h)\n");
        return false;
      }
    bool seen = false;
    const int n = uos_wifi_scan (WIFI_SSID, &seen);
    if (n <= 0 || !seen)
      {
        trace::printf ("wifi-echo: '%s' not found (scan %d)\n", WIFI_SSID, n);
        return false;
      }
    const int j = uos_wifi_join (WIFI_SSID, WIFI_PASSWORD);
    if (j != 1)
      {
        trace::printf ("wifi-echo: join '%s' failed (%d)\n", WIFI_SSID, j);
        return false;
      }
    uos_wifi_ps_none ();

    uint32_t ip = 0, mask = 0, gw = 0;
    const int d = uos_net_start (20000, &ip, &mask, &gw);
    if (d != 1)
      {
        trace::printf ("wifi-echo: no address by DHCP (%d)\n", d);
        return false;
      }

    uos_echo_result res;
    const int r = uos_echo_run (ip, 150000, &res);
    uint32_t rx, rx_dropped, tx, tx_errors;
    uos_net_stats (&rx, &rx_dropped, &tx, &tx_errors);
    trace::printf ("wifi-echo: board: TCP %u bytes in %u connection(s), UDP "
                   "%u datagrams (%u bytes), %u beacons, %u ms\n",
                   (unsigned)res.tcp_bytes, (unsigned)res.tcp_connections,
                   (unsigned)res.udp_datagrams, (unsigned)res.udp_bytes,
                   (unsigned)res.beacons, (unsigned)res.elapsed_ms);
    trace::printf ("wifi-echo: frames: rx %u (%u dropped), tx %u (%u "
                   "errors)\n",
                   (unsigned)rx, (unsigned)rx_dropped, (unsigned)tx,
                   (unsigned)tx_errors);
    g_message_seen = res.message_seen;
    std::snprintf (g_message, sizeof (g_message), "%s", res.message);
    g_host_ip = res.host_ip;
    // The PC, pinged at the address it sent, while still on the network.
    bool ping_ok = false;
    if (res.message_seen && res.host_ip != 0)
      {
        uos_ping (res.host_ip, ping_count, &g_ping);
        g_pinged = true;
        ping_ok = g_ping.received >= ping_needed;
      }
    else
      {
        trace::printf ("wifi-echo: the PC sent no address, no ping\n");
      }
    if (r != 1)
      {
        trace::printf ("wifi-echo: no report from the PC\n");
        return false;
      }
    trace::printf ("wifi-echo: PC: %s, TCP %u bytes, UDP %u sent / %u "
                   "back\n",
                   res.host_pass ? "PASS" : "FAIL",
                   (unsigned)res.host_tcp_bytes, (unsigned)res.host_udp_sent,
                   (unsigned)res.host_udp_back);
    trace::printf ("wifi-echo: board and PC %s\n",
                   res.pass ? "agree" : "DISAGREE");
    if (!ping_ok)
      {
        trace::printf ("wifi-echo: ping: %d of %d replies, %d needed\n",
                       g_pinged ? g_ping.received : 0, ping_count,
                       ping_needed);
      }
    return res.pass && ping_ok;
  }
} // namespace

// os_main(): run by the kernel's main thread, the scheduler running (the
// Wi-Fi stack blocks).
int
os_main (int argc, char* argv[])
{
  (void)argc;
  (void)argv;
  uart::write ("\nwifi-echo: WPA2 join, DHCP, TCP/IP exchange with the PC "
               "(stage 3)\n");
  const bool ok = run ();
  uos_wifi_leave ();
  // At the end of the test, on the UART log: the PC's text message.
  if (g_message_seen)
    {
      char line[128]; // 34 + up to 63 + 2
      std::snprintf (line, sizeof (line),
                     "wifi-echo: message from the PC: \"%s\"\n", g_message);
      uart::write (line);
    }
  else
    {
      uart::write ("wifi-echo: no message from the PC\n");
    }
  // Then the ping of the PC.
  print_ping ();
  if (ok)
    {
      uart::write ("RESULT: PASS (wifi-echo)\n");
      hw_result::ok ();
    }
  else
    {
      uart::write ("RESULT: FAIL (wifi-echo)\n");
      hw_result::fail ();
    }
  return 0;
}
