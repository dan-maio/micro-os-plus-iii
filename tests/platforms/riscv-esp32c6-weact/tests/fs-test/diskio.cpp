/*
 * diskio.cpp -- fs-test: FatFs's disk layer on the board's SPI flash.
 *
 * One drive (0): FS_SECTORS sectors of 4 KiB from flash offset FS_BASE
 * (0x500000..0x7FFFFF, 3 MiB). A FatFs sector is one flash erase sector, so
 * writing one is erase + program, nothing else on the flash is touched;
 * reads go through SPI1, not the cache (the region is not mapped).
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <flash.hpp>

#include "ff.h"

#include "diskio.h"

#include "fs-layout.h"

namespace
{
  bool g_ready;
} // namespace

extern "C" DSTATUS
disk_status (BYTE pdrv)
{
  return (pdrv == 0 && g_ready) ? 0 : STA_NOINIT;
}

extern "C" DSTATUS
disk_initialize (BYTE pdrv)
{
  if (pdrv != 0)
    {
      return STA_NOINIT;
    }
  // The flash answers its status command.
  g_ready = flash::status () >= 0;
  return g_ready ? 0 : STA_NOINIT;
}

extern "C" DRESULT
disk_read (BYTE pdrv, BYTE* buff, LBA_t sector, UINT count)
{
  if (pdrv != 0 || !g_ready)
    {
      return RES_NOTRDY;
    }
  if (sector + count > FS_SECTORS)
    {
      return RES_PARERR;
    }
  return flash::read_data (FS_BASE + sector * FS_SECTOR_SIZE, buff,
                      count * FS_SECTOR_SIZE)
             ? RES_OK
             : RES_ERROR;
}

extern "C" DRESULT
disk_write (BYTE pdrv, const BYTE* buff, LBA_t sector, UINT count)
{
  if (pdrv != 0 || !g_ready)
    {
      return RES_NOTRDY;
    }
  if (sector + count > FS_SECTORS)
    {
      return RES_PARERR;
    }
  for (UINT i = 0; i < count; ++i)
    {
      const std::uint32_t off = FS_BASE + (sector + i) * FS_SECTOR_SIZE;
      if (!flash::erase_sector (off)
          || !flash::write_data (off, buff + i * FS_SECTOR_SIZE, FS_SECTOR_SIZE))
        {
          return RES_ERROR;
        }
      ++g_sectors_written;
    }
  return RES_OK;
}

extern "C" DRESULT
disk_ioctl (BYTE pdrv, BYTE cmd, void* buff)
{
  if (pdrv != 0 || !g_ready)
    {
      return RES_NOTRDY;
    }
  switch (cmd)
    {
    case CTRL_SYNC:
      return RES_OK; // every write is complete when disk_write returns
    case GET_SECTOR_COUNT:
      *static_cast<LBA_t*> (buff) = FS_SECTORS;
      return RES_OK;
    case GET_SECTOR_SIZE:
      *static_cast<WORD*> (buff) = FS_SECTOR_SIZE;
      return RES_OK;
    case GET_BLOCK_SIZE:
      *static_cast<DWORD*> (buff) = 1; // erase block, in sectors
      return RES_OK;
    default:
      return RES_PARERR;
    }
}

std::uint32_t g_sectors_written;
