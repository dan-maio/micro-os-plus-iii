/*
 * led.hpp -- the WeAct ESP32-C6-A's WS2812 RGB LED on GPIO8 (the red LED
 * is the power LED). "On" is a dim white, "off" all zero.
 *
 * Copyright (c) 2026 Dan. MIT license.
 */
#pragma once

#include <cstdint>

namespace led
{
  void
  init (void);

  void
  on (void);

  void
  off (void);

  void
  toggle (void);

  bool
  is_on (void);

  // Any colour (0..255 per channel); the board's WS2812 only.
  void
  set_rgb (std::uint8_t r, std::uint8_t g, std::uint8_t b);
} // namespace led
