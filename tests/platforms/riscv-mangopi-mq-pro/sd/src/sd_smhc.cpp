/*
 * sd_smhc.cpp -- `sd::SdCard` on the MangoPi MQ-Pro's SDC0 (sd_smhc.hpp).
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#include <sd_smhc.hpp>

#include <cstdint>
#include <cstring>

namespace sd
{
  namespace
  {
    // One sector, word aligned, for the buffers the driver cannot take as
    // they are. The block device serialises its callers, so one is enough.
    alignas (8) std::uint8_t bounce[kSectorSize];

    bool
    aligned (const void* p)
    {
      return (reinterpret_cast<std::uintptr_t> (p) & 3u) == 0;
    }
  } // namespace

  void
  SdCard::failed (Result r)
  {
    result_ = r;
    const char* why = hw_.last_error ();
    err_ = (why != nullptr && why[0] != '\0') ? why : "card error";
  }

  bool
  SdCard::init ()
  {
    if (hw_.init ())
      {
        result_ = Result::ok;
        err_ = "no error";
        return true;
      }
    // The driver says how far it got only as text; a card that never left
    // CMD0/ACMD41 is what "no card" means here.
    failed (hw_.last_command () <= 41u ? Result::err_no_card
                                       : Result::err_timeout);
    return false;
  }

  bool
  SdCard::range_ok (std::uint32_t lba, std::uint32_t count)
  {
    if (!hw_.ready ())
      {
        result_ = Result::err_no_card;
        err_ = "no card";
        return false;
      }
    const std::uint32_t total = sector_count ();
    if (count == 0 || lba > total || count > total - lba)
      {
        result_ = Result::err_range;
        err_ = "LBA range beyond end of card";
        return false;
      }
    return true;
  }

  bool
  SdCard::read_sectors (std::uint32_t lba, std::uint32_t count, void* dst)
  {
    if (!range_ok (lba, count))
      {
        return false;
      }
    if (aligned (dst))
      {
        if (!hw_.read_blocks (lba, dst, count))
          {
            failed (Result::err_timeout);
            return false;
          }
      }
    else
      {
        auto* out = static_cast<std::uint8_t*> (dst);
        for (std::uint32_t i = 0; i < count; ++i)
          {
            if (!hw_.read_blocks (lba + i, bounce, 1))
              {
                failed (Result::err_timeout);
                return false;
              }
            std::memcpy (out + i * kSectorSize, bounce, kSectorSize);
          }
      }
    result_ = Result::ok;
    err_ = "no error";
    return true;
  }

  bool
  SdCard::write_sectors (std::uint32_t lba, std::uint32_t count,
                         const void* src)
  {
    if (!range_ok (lba, count))
      {
        return false;
      }
    if (aligned (src))
      {
        if (!hw_.write_blocks (lba, src, count))
          {
            failed (Result::err_timeout);
            return false;
          }
      }
    else
      {
        const auto* in = static_cast<const std::uint8_t*> (src);
        for (std::uint32_t i = 0; i < count; ++i)
          {
            std::memcpy (bounce, in + i * kSectorSize, kSectorSize);
            if (!hw_.write_blocks (lba + i, bounce, 1))
              {
                failed (Result::err_timeout);
                return false;
              }
          }
      }
    result_ = Result::ok;
    err_ = "no error";
    return true;
  }
} // namespace sd
