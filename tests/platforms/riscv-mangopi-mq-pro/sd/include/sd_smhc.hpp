/*
 * sd_smhc.hpp -- the MangoPi MQ-Pro's microSD card behind `sd::SdCard`.
 *
 * The storage package (micro-os-plus-iii-devices-storage, sd.hpp) hands over
 * to this file when the board defines SD_BACKEND_SMHC. The driver itself is
 * the board's SDC0 driver, wifi/src/sd/sd_card.{hpp,cpp} (the Allwinner SMHC
 * block, polled PIO through its 32-bit FIFO, 4-bit at 25 MHz), unchanged: the
 * one wifi-net's SD thread already uses. What this file adds is only the shape
 * the posix-io block device (sd-block-device.h) and the portable storage tests
 * expect: `sd::SdCard`'s eight methods, forwarding to `mqpro::sd::card`.
 *
 * The driver moves 32-bit words through the caller's buffer, so a buffer that
 * is not word aligned (FatFs may pass a user buffer straight through) goes by
 * an aligned bounce sector.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#pragma once

#include <cstdint>

#include "sd/sd_card.hpp"

namespace sd
{
  // 512-byte logical sector. Declared here as well as in sd.hpp's SDHCI
  // branch, because exactly one of the two branches is ever compiled.
  inline constexpr std::uint32_t kSectorSize = 512u;

  class SdCard
  {
  public:
    // Same names as the other back ends'. The D1 driver reports a string, so
    // the mapping is coarse: last_error() carries the detail.
    enum class Result
    {
      ok,
      err_no_card,
      err_timeout,
      err_crc,
      err_cmd,
      err_voltage,
      err_unsupported,
      err_range,
    };

    SdCard () = default;
    SdCard (const SdCard&) = delete;
    SdCard&
    operator= (const SdCard&) = delete;

    bool
    init ();

    [[nodiscard]] std::uint32_t
    sector_count () const noexcept
    {
      return static_cast<std::uint32_t> (hw_.info ().capacity_blocks);
    }
    [[nodiscard]] std::uint64_t
    capacity_bytes () const noexcept
    {
      return hw_.info ().capacity_blocks * kSectorSize;
    }
    [[nodiscard]] bool
    high_capacity () const noexcept
    {
      return hw_.info ().high_capacity;
    }
    [[nodiscard]] bool
    ready () const noexcept
    {
      return hw_.ready ();
    }
    [[nodiscard]] const char*
    last_error () const noexcept
    {
      return err_;
    }
    [[nodiscard]] Result
    last_result () const noexcept
    {
      return result_;
    }

    bool
    read_sectors (std::uint32_t lba, std::uint32_t count, void* dst);
    bool
    write_sectors (std::uint32_t lba, std::uint32_t count, const void* src);

    /// The driver underneath, for a test that wants its diagnostics.
    [[nodiscard]] mqpro::sd::card&
    hw () noexcept
    {
      return hw_;
    }

  private:
    bool
    range_ok (std::uint32_t lba, std::uint32_t count);
    void
    failed (Result r);

    mqpro::sd::card hw_{};
    Result result_ = Result::ok;
    const char* err_ = "no error";
  };
} // namespace sd
