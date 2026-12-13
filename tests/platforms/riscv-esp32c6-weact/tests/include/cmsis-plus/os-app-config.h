/*
 * os-app-config.h -- the WeAct ESP32-C6-A's say in a harness suite's
 * configuration.
 *
 * The kernel reads os-app-config.h only for the harness suites
 * (OS_USE_OS_APP_CONFIG_H). This directory is searched before the suite's,
 * so this file is found first: it hands over to the suite's own file and
 * then adjusts what does not fit the board.
 *
 * The images run in a 320 KiB SRAM window (linker.ld). The RTOS arena
 * (OS_INTEGER_RTOS_DYNAMIC_MEMORY_SIZE_BYTES) is carved from the free store
 * at start-up: rtos-apis asks for 512 KiB. It is capped here, and the FatFs
 * sub-test (a 32 KiB working buffer, RAM disks of ~33 MiB) is left out, as
 * on the Pico 2.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#ifndef ESP32C6_WEACT_OS_APP_CONFIG_H_
#define ESP32C6_WEACT_OS_APP_CONFIG_H_

#include_next <cmsis-plus/os-app-config.h>

#if defined(OS_INTEGER_RTOS_DYNAMIC_MEMORY_SIZE_BYTES)
#undef OS_INTEGER_RTOS_DYNAMIC_MEMORY_SIZE_BYTES
#define OS_INTEGER_RTOS_DYNAMIC_MEMORY_SIZE_BYTES (96 * 1024)
#endif

#if !defined(OS_EXCLUDE_RTOS_APIS_FATFS)
#define OS_EXCLUDE_RTOS_APIS_FATFS
#endif

#endif /* ESP32C6_WEACT_OS_APP_CONFIG_H_ */
