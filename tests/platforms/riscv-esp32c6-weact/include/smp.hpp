/*
 * smp.hpp -- WeAct ESP32-C6-A: one core; the RAM the tests may use.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */
#pragma once

#include <cmsis-plus/rtos/port/os-decls.h>

#define PORT_RAM_BASE 0x40800000ULL
#define PORT_RAM_END 0x4086E610ULL
