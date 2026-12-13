/*
 * sha256.hpp -- fs-test: SHA-256 (FIPS 180-4), for the files' check.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */

#pragma once

#include <cstddef>
#include <cstdint>

class sha256
{
public:
  sha256 ();
  void
  update (const void* data, std::size_t n);
  void
  final (std::uint8_t digest[32]);

  static void
  hash (const void* data, std::size_t n, std::uint8_t digest[32]);

private:
  void
  block (const std::uint8_t* p);

  std::uint32_t h_[8];
  std::uint8_t buf_[64];
  std::size_t used_;
  std::uint64_t bits_;
};
