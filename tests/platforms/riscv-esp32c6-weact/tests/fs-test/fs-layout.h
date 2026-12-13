/*
 * fs-layout.h -- fs-test: where the filesystem lives in the flash.
 *
 * 0x000000..0x3FFFFF  the flash's original firmware (never written)
 * 0x400000..0x4FFFFF  the code part of the flash images (CTest writes it)
 * 0x500000..0x7FFFFF  this FatFs volume, 768 sectors of 4 KiB
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#pragma once

#include <cstdint>

inline constexpr std::uint32_t FS_BASE = 0x500000u;
inline constexpr std::uint32_t FS_SIZE = 0x300000u; // 3 MiB
inline constexpr std::uint32_t FS_SECTOR_SIZE = 4096u;
inline constexpr std::uint32_t FS_SECTORS = FS_SIZE / FS_SECTOR_SIZE;

// Sectors written (erase + program) since start, for the log.
extern std::uint32_t g_sectors_written;
