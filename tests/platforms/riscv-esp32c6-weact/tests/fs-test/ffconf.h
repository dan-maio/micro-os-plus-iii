/*
 * ffconf.h -- FatFs R0.16 (ESP-IDF's copy, components/fatfs/src, compiled
 * unchanged) for fs-test: one volume on the board's SPI flash,
 * 0x500000..0x7FFFFF, 4 KiB sectors (the flash's erase unit); 8.3 names,
 * one thread, no clock.
 *
 * The build copies ff.c, ff.h and diskio.h next to this file (ff.h includes
 * "ffconf.h" from its own folder first, which in ESP-IDF's tree is
 * ESP-IDF's FreeRTOS configuration).
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#ifndef _FFCONF_DEFINED
#define _FFCONF_DEFINED

#define FFCONF_DEF 80386 /* Revision ID */

/* Functions */
#define FF_FS_READONLY 0
#define FF_FS_MINIMIZE 0
#define FF_USE_FIND 0
#define FF_USE_MKFS 1
#define FF_USE_FASTSEEK 0
#define FF_USE_EXPAND 0
#define FF_USE_CHMOD 0
#define FF_USE_LABEL 0
#define FF_USE_FORWARD 0
#define FF_USE_STRFUNC 0
#define FF_PRINT_LLI 0
#define FF_PRINT_FLOAT 0
#define FF_STRF_ENCODE 0

/* Names: 8.3, code page 437 (no Unicode tables needed) */
#define FF_CODE_PAGE 437
#define FF_USE_LFN 0
#define FF_MAX_LFN 255
#define FF_LFN_UNICODE 0
#define FF_LFN_BUF 255
#define FF_SFN_BUF 12
#define FF_FS_RPATH 0
#define FF_PATH_DEPTH 10

/* Volumes */
#define FF_VOLUMES 1
#define FF_STR_VOLUME_ID 0
#define FF_VOLUME_STRS "FLASH"
#define FF_MULTI_PARTITION 0
#define FF_MIN_SS 4096
#define FF_MAX_SS 4096
#define FF_LBA64 0
#define FF_MIN_GPT 0x10000000
#define FF_USE_TRIM 0

/* System */
#define FF_FS_TINY 0
#define FF_FS_EXFAT 0
#define FF_FS_NORTC 1
#define FF_NORTC_MON 12
#define FF_NORTC_MDAY 13
#define FF_NORTC_YEAR 2026
#define FF_FS_CRTIME 0
#define FF_FS_NOFSINFO 0
#define FF_FS_LOCK 0
#define FF_FS_REENTRANT 0
#define FF_FS_TIMEOUT 1000

/* ESP-IDF's addition: buffers of FF_MAX_SS bytes inside FATFS and FIL. */
#define FF_USE_DYN_BUFFER 0

#endif /* _FFCONF_DEFINED */
