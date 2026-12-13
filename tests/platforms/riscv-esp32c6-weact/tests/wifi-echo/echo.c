/*
 * echo.c -- wifi-echo: the board's side of the TCP/IP test with the PC
 * (scripts/wifi-host.py exchange), on lwIP's netconn API.
 *
 *   UDP 5001  beacon, broadcast once a second:
 *             "ESP32C6-WIFI <ip> 5000"
 *   TCP 5000  echo: every byte back as it comes; bytes counted
 *   UDP 5000  echo: every datagram back to its sender; counted
 *   UDP 5002  control: a text message from the PC,
 *             "ESP32C6-MSG [ip=<PC's address>] <text>" (default
 *             "hello!"), answered with
 *             "ESP32C6-MSG-OK <length>" and printed on the UART log at the
 *             end of the test; then the PC's report when it is done,
 *             "ESP32C6-DONE <PASS|FAIL> tcp=<bytes> udp_sent=<n>
 *              udp_back=<m>"
 *             answered (several times, UDP) with
 *             "ESP32C6-ACK <PASS|FAIL> tcp=<bytes> udp=<n>"
 *
 * The board's verdict: the PC's message arrived, the PC says PASS, and
 * the board's own counts agree
 * with the PC's -- every TCP byte the PC got back went through the board
 * (equal), every UDP datagram the PC got back was echoed by the board
 * (udp_back <= board's count <= udp_sent).
 *
 * uos_ping(): ICMP echo requests on a raw netconn (lwIP's raw API), used
 * to ping the PC at the address it sent with its message.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "lwip/api.h"
#include "lwip/def.h"
#include "lwip/icmp.h"
#include "lwip/inet_chksum.h"
#include "lwip/prot/ip.h"
#include "lwip/ip_addr.h"
#include "lwip/sys.h"

#include "echo.h"
#include "wifi-glue.h"

#define ECHO_PORT 5000
#define BEACON_PORT 5001
#define CONTROL_PORT 5002

static volatile uint32_t g_tcp_bytes;
static volatile uint32_t g_tcp_connections;
static volatile uint32_t g_udp_datagrams;
static volatile uint32_t g_udp_bytes;

static void
tcp_echo_thread (void* arg)
{
  (void)arg;
  struct netconn* listener = netconn_new (NETCONN_TCP);
  netconn_bind (listener, IP4_ADDR_ANY, ECHO_PORT);
  netconn_listen (listener);
  for (;;)
    {
      struct netconn* conn;
      if (netconn_accept (listener, &conn) != ERR_OK)
        {
          continue;
        }
      g_tcp_connections++;
      struct netbuf* nb;
      while (netconn_recv (conn, &nb) == ERR_OK)
        {
          do
            {
              void* data;
              u16_t len;
              netbuf_data (nb, &data, &len);
              if (netconn_write (conn, data, len, NETCONN_COPY) != ERR_OK)
                {
                  break;
                }
              g_tcp_bytes += len;
            }
          while (netbuf_next (nb) >= 0);
          netbuf_delete (nb);
        }
      netconn_close (conn);
      netconn_delete (conn);
    }
}

static void
udp_echo_thread (void* arg)
{
  (void)arg;
  struct netconn* conn = netconn_new (NETCONN_UDP);
  netconn_bind (conn, IP4_ADDR_ANY, ECHO_PORT);
  for (;;)
    {
      struct netbuf* nb;
      if (netconn_recv (conn, &nb) != ERR_OK)
        {
          continue;
        }
      const u16_t len = netbuf_len (nb);
      // The same buffer back to where it came from.
      if (netconn_sendto (conn, nb, netbuf_fromaddr (nb), netbuf_fromport (nb))
          == ERR_OK)
        {
          g_udp_datagrams++;
          g_udp_bytes += len;
        }
      netbuf_delete (nb);
    }
}

static void
send_text (struct netconn* conn, const ip_addr_t* to, u16_t port,
           const char* text)
{
  struct netbuf* nb = netbuf_new ();
  if (nb == NULL)
    {
      return;
    }
  const size_t n = strlen (text);
  void* p = netbuf_alloc (nb, (u16_t)n);
  if (p != NULL)
    {
      memcpy (p, text, n);
      netconn_sendto (conn, nb, to, port);
    }
  netbuf_delete (nb);
}

int
uos_echo_run (uint32_t ip, uint32_t timeout_ms, struct uos_echo_result* res)
{
  memset (res, 0, sizeof (*res));
  sys_thread_new ("tcp-echo", tcp_echo_thread, NULL, 4096, 10);
  sys_thread_new ("udp-echo", udp_echo_thread, NULL, 4096, 10);

  struct netconn* ctl = netconn_new (NETCONN_UDP);
  netconn_bind (ctl, IP4_ADDR_ANY, CONTROL_PORT);
  netconn_set_recvtimeout (ctl, 1000);

  ip4_addr_t me;
  ip4_addr_set_u32 (&me, ip);
  char beacon[48];
  snprintf (beacon, sizeof (beacon), "ESP32C6-WIFI %s %u", ip4addr_ntoa (&me),
            (unsigned)ECHO_PORT);
  trace_printf ("echo: TCP and UDP echo on port %u; beacon '%s' to UDP %u "
                "every second; report expected on UDP %u\n",
                (unsigned)ECHO_PORT, beacon, (unsigned)BEACON_PORT,
                (unsigned)CONTROL_PORT);

  const uint32_t t0 = uos_wifi_time_ms ();
  uint32_t last_beacon = t0 - 1000;
  ip_addr_t peer;
  u16_t peer_port = 0;
  bool reported = false;
  while (uos_wifi_time_ms () - t0 < timeout_ms)
    {
      // Beacons until the PC has started the exchange (its first TCP
      // connection), then every 5 s.
      const uint32_t now = uos_wifi_time_ms ();
      const uint32_t period = g_tcp_connections != 0 ? 5000 : 1000;
      if (now - last_beacon >= period)
        {
          send_text (ctl, IP4_ADDR_BROADCAST, BEACON_PORT, beacon);
          res->beacons++;
          last_beacon = now;
        }
      struct netbuf* nb;
      if (netconn_recv (ctl, &nb) != ERR_OK)
        {
          continue;
        }
      char text[128];
      const u16_t n = netbuf_copy (nb, text, sizeof (text) - 1);
      text[n] = '\0';
      ip_addr_copy (peer, *netbuf_fromaddr (nb));
      peer_port = netbuf_fromport (nb);
      netbuf_delete (nb);

      if (strncmp (text, "ESP32C6-MSG ", 12) == 0)
        {
          // Kept for the log; answered every time (the PC repeats it until
          // it has the answer).
          const char* body = text + 12;
          unsigned a, b, c, d;
          int used = 0;
          if (sscanf (body, "ip=%u.%u.%u.%u %n", &a, &b, &c, &d, &used) == 4
              && used > 0 && a < 256 && b < 256 && c < 256 && d < 256)
            {
              ip4_addr_t h;
              IP4_ADDR (&h, a, b, c, d);
              res->host_ip = ip4_addr_get_u32 (&h);
              body += used;
            }
          strncpy (res->message, body, sizeof (res->message) - 1);
          res->message[sizeof (res->message) - 1] = '\0';
          res->message_seen = true;
          char ok[32];
          snprintf (ok, sizeof (ok), "ESP32C6-MSG-OK %u",
                    (unsigned)strlen (res->message));
          send_text (ctl, &peer, peer_port, ok);
          continue;
        }

      char verdict[8] = "";
      unsigned long tcp = 0, sent = 0, back = 0;
      if (sscanf (text, "ESP32C6-DONE %7s tcp=%lu udp_sent=%lu udp_back=%lu",
                  verdict, &tcp, &sent, &back)
          == 4)
        {
          res->host_pass = strcmp (verdict, "PASS") == 0;
          res->host_tcp_bytes = tcp;
          res->host_udp_sent = sent;
          res->host_udp_back = back;
          reported = true;
          break;
        }
      trace_printf ("echo: unexpected control datagram '%s'\n", text);
    }

  res->elapsed_ms = uos_wifi_time_ms () - t0;
  res->tcp_bytes = g_tcp_bytes;
  res->tcp_connections = g_tcp_connections;
  res->udp_datagrams = g_udp_datagrams;
  res->udp_bytes = g_udp_bytes;
  if (!reported)
    {
      netconn_delete (ctl);
      return 0;
    }

  res->pass = res->message_seen && res->host_pass && res->tcp_bytes > 0
              && res->tcp_bytes == res->host_tcp_bytes
              && res->udp_datagrams > 0
              && res->udp_datagrams >= res->host_udp_back
              && res->udp_datagrams <= res->host_udp_sent;

  // The answer, a few times over a second (UDP; the PC takes the first,
  // and the board's session must not end before the PC has it).
  char ack[96];
  snprintf (ack, sizeof (ack), "ESP32C6-ACK %s tcp=%lu udp=%lu",
            res->pass ? "PASS" : "FAIL", (unsigned long)res->tcp_bytes,
            (unsigned long)res->udp_datagrams);
  for (int i = 0; i < 5; i++)
    {
      send_text (ctl, &peer, peer_port, ack);
      uos_wifi_task_delay (20); // 200 ms
    }
  netconn_delete (ctl);
  return 1;
}

// ---------------------------------------------------------------------------
// Ping.

#define PING_ID 0xC6C6
#define PING_DATA 32

int
uos_ping (uint32_t target, int count, struct uos_ping_result* res)
{
  memset (res, 0, sizeof (*res));
  if (count > UOS_PING_MAX)
    {
      count = UOS_PING_MAX;
    }
  res->target = target;
  res->bytes = PING_DATA;
  for (int i = 0; i < UOS_PING_MAX; i++)
    {
      res->rtt_us[i] = -1;
    }

  struct netconn* conn
      = netconn_new_with_proto_and_callback (NETCONN_RAW, IP_PROTO_ICMP, NULL);
  if (conn == NULL)
    {
      return 0;
    }
  netconn_set_recvtimeout (conn, 50);
  ip_addr_t to;
  ip_addr_set_ip4_u32 (&to, target);

  uint64_t sum = 0;
  for (int seq = 1; seq <= count; seq++)
    {
      // Echo request: header + PING_DATA bytes, checksum over both.
      uint8_t pkt[sizeof (struct icmp_echo_hdr) + PING_DATA];
      struct icmp_echo_hdr* h = (struct icmp_echo_hdr*)pkt;
      h->type = ICMP_ECHO;
      h->code = 0;
      h->chksum = 0;
      h->id = lwip_htons (PING_ID);
      h->seqno = lwip_htons ((u16_t)seq);
      for (int i = 0; i < PING_DATA; i++)
        {
          pkt[sizeof (*h) + i] = (uint8_t)('a' + i % 26);
        }
      h->chksum = inet_chksum (pkt, sizeof (pkt));

      struct netbuf* nb = netbuf_new ();
      void* p = nb != NULL ? netbuf_alloc (nb, sizeof (pkt)) : NULL;
      if (p == NULL)
        {
          if (nb != NULL)
            {
              netbuf_delete (nb);
            }
          continue;
        }
      memcpy (p, pkt, sizeof (pkt));
      const int64_t t0 = uos_wifi_time_us ();
      const err_t e = netconn_sendto (conn, nb, &to, 0);
      netbuf_delete (nb);
      res->count++;
      if (e != ERR_OK)
        {
          trace_printf ("ping: send %d failed (%d)\n", seq, (int)e);
        }

      // The reply: the raw netconn gets every ICMP packet, IP header
      // included; take the echo reply from the target with this id/seq.
      while (e == ERR_OK && uos_wifi_time_us () - t0 < 1000000)
        {
          struct netbuf* rb;
          if (netconn_recv (conn, &rb) != ERR_OK)
            {
              continue;
            }
          const int64_t t1 = uos_wifi_time_us ();
          uint8_t in[128];
          const u16_t n = netbuf_copy (rb, in, sizeof (in));
          const bool from_target
              = ip4_addr_get_u32 (ip_2_ip4 (netbuf_fromaddr (rb))) == target;
          netbuf_delete (rb);
          if (n < 20 || !from_target)
            {
              continue;
            }
          const unsigned ihl = (unsigned)(in[0] & 0x0F) * 4u;
          if (n < ihl + sizeof (struct icmp_echo_hdr))
            {
              continue;
            }
          const struct icmp_echo_hdr* r
              = (const struct icmp_echo_hdr*)(in + ihl);
          if (r->type == ICMP_ER && lwip_ntohs (r->id) == PING_ID
              && lwip_ntohs (r->seqno) == seq)
            {
              const uint32_t us = (uint32_t)(t1 - t0);
              res->rtt_us[seq - 1] = (int32_t)us;
              res->ttl[seq - 1] = in[8];
              if (res->received == 0 || us < res->min_us)
                {
                  res->min_us = us;
                }
              if (us > res->max_us)
                {
                  res->max_us = us;
                }
              sum += us;
              res->received++;
              break;
            }
        }
      // One request a second.
      while (seq < count && uos_wifi_time_us () - t0 < 1000000)
        {
          uos_wifi_task_delay (1);
        }
    }
  if (res->received > 0)
    {
      res->avg_us = (uint32_t)(sum / (uint64_t)res->received);
    }
  netconn_delete (conn);
  return res->received;
}
