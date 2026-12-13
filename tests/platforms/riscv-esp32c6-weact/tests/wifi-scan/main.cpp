/*
 * wifi-scan -- WeAct ESP32-C6-A: stage 1 of the Wi-Fi tests.
 *
 * Starts Espressif's Wi-Fi libraries on µOS++ (through the adapter in
 * wifi-osi.cpp / wifi-hw.cpp / wifi-idf.c, no ESP-IDF and no FreeRTOS),
 * scans all channels once as a station and lists the access points.
 *
 * PASS: at least one access point found. The network named in
 * wifi-credentials.h (git-ignored; see wifi-credentials.h.example) is
 * reported as seen or not, without affecting the verdict.
 *
 * The libraries' code runs from flash (linker-wifi.ld): OpenOCD writes it at
 * flash offset 0x400000 and the board maps it at 0x42400000 before main().
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <cmsis-plus/rtos/os.h>
#include <cmsis-plus/diag/trace.h>

#include <hw_result.hpp>
#include <uart.hpp>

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

// os_main(), not main(): the kernel's main() (weak) starts the scheduler and
// runs this in the main thread. A main() here would replace it and run from
// start-up, with interrupts masked and no scheduler -- every blocking call
// of the Wi-Fi stack would spin.
int
os_main (int argc, char* argv[])
{
  (void)argc;
  (void)argv;
  uart::write ("\nwifi-scan: Wi-Fi station scan and WPA2 join (stage 2)\n");
  bool seen = false;
  const int n = uos_wifi_scan (WIFI_SSID, &seen);
  if (WIFI_SSID[0] != '\0' && n >= 0)
    {
      trace::printf ("wifi-scan: '%s' %s\n", WIFI_SSID,
                     seen ? "seen" : "NOT seen");
    }
  bool ok = n > 0;
  if (!ok)
    {
      trace::printf ("wifi-scan: scan result %d\n", n);
    }
  else if (!seen)
    {
      ok = false; // nothing to join
    }
  else
    {
      const int j = uos_wifi_join (WIFI_SSID, WIFI_PASSWORD);
      trace::printf ("wifi-scan: join '%s': %s (%d)\n", WIFI_SSID,
                     j == 1 ? "connected" : "FAILED", j);
      ok = (j == 1);
      uos_wifi_leave ();
    }
  if (ok)
    {
      uart::write ("RESULT: PASS (wifi-scan)\n");
      hw_result::ok ();
    }
  else
    {
      uart::write ("RESULT: FAIL (wifi-scan)\n");
      hw_result::fail ();
    }
  return 0;
}
