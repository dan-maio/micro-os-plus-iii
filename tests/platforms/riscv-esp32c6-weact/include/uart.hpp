/*
 * uart.hpp -- WeAct ESP32-C6-A: the console's UART and the banner names.
 *
 * UART0 (GPIO16 TX / GPIO17 RX, 115200 8N1) goes through the board's
 * USB-UART bridge (the "UART" USB-C). The driver is the device package's
 * (esp32c6-uart.hpp); as on every platform, this header also names the
 * board for the portable tests' banners.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#pragma once

#include <esp32c6-uart.hpp>

#define PORT_BANNER_LONG "WeAct ESP32-C6-A (ESP32-C6, RV32IMAC)"
#define PORT_BANNER_SHORT "ESP32-C6-A"
#define PORT_BANNER_ISA "RV32IMAC"
#define PORT_BANNER_CPU "ESP32-C6 HP core"
