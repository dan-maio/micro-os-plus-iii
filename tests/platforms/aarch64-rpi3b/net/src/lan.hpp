// lan.hpp - the Raspberry Pi 3 B Ethernet: the SMSC LAN9514, a USB 2.0 hub
// whose port 1 is its own 10/100 Ethernet controller (USB 0424:ec00), with
// the PHY inside (MII address 1). It hangs off the BCM2837's DWC2 core, so
// every register access is a USB vendor control transfer and every frame a
// bulk transfer (usb_host.hpp).
//
// A polled driver, no interrupts: one thread owns it and calls poll().
// The same interface as the Raspberry Pi 4 B's GENET driver, so the lwIP
// glue (net.cpp) and the test application (eth_app.cpp) are shared.
//
//   start()            bring up the USB host, enumerate the hub and the
//                      Ethernet controller, reset it, set the address,
//                      start auto-negotiation
//   poll()             hand received frames to the receive handler; follow
//                      the PHY link and report changes to the link handler
//   send_ethernet()    transmit one frame (the MAC appends the FCS)

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace rpi3b::lan
{
  using mac_address = std::array<std::uint8_t, 6>;
  using receive_handler
      = void (*) (std::span<const std::uint8_t> frame) noexcept;
  using link_handler = void (*) (bool up) noexcept;

  struct statistics
  {
    std::uint32_t rx_frames{ 0 };
    std::uint32_t rx_errors{ 0 };
    std::uint32_t tx_frames{ 0 };
    std::uint32_t tx_errors{ 0 };
    std::uint32_t link_changes{ 0 };
  };

  /// Bring the controller up. False when the USB host finds no LAN9514
  /// Ethernet controller or its PHY does not respond.
  [[nodiscard]] bool start () noexcept;

  /// Service the receive endpoint and the link. Call often (every 1-2 ms).
  void poll () noexcept;

  /// Send one Ethernet frame (destination, source, type, payload; no FCS).
  [[nodiscard]] bool
  send_ethernet (std::span<const std::uint8_t> frame) noexcept;

  void set_receive_handler (receive_handler handler) noexcept;
  void set_link_handler (link_handler handler) noexcept;

  [[nodiscard]] const mac_address& address () noexcept;
  [[nodiscard]] bool linked () noexcept;
  /// Negotiated speed in Mbit/s (10, 100); 0 while the link is down.
  [[nodiscard]] unsigned speed () noexcept;
  [[nodiscard]] bool full_duplex () noexcept;
  /// PHY identifier, (PHYSID1 << 16) | PHYSID2.
  [[nodiscard]] std::uint32_t phy_id () noexcept;
  /// The controller's ID_REV register: chip id (0xec00) << 16 | revision.
  [[nodiscard]] std::uint32_t version () noexcept;
  /// Where the MAC address came from: "firmware" or "local".
  [[nodiscard]] const char* address_source () noexcept;

  [[nodiscard]] const statistics& stats () noexcept;

  /// Send one frame to ourselves and expect it back, without a cable.
  /// `through_phy` loops in the PHY; otherwise in the MAC. Usable only while
  /// the link is down; restarts auto-negotiation afterwards.
  [[nodiscard]] bool loopback_test (bool through_phy) noexcept;

  /// Restart auto-negotiation. `gigabit` is ignored: the PHY is 10/100.
  void renegotiate (bool gigabit) noexcept;

  /// The PHY's state as short text, for a result line when the console is
  /// not being read.
  void phy_summary (char* text, std::size_t size) noexcept;

  /// Print the PHY's basic registers: the evidence when a link stays down.
  void print_phy () noexcept;

  /// Print what the USB host found (devices, root port), for the log.
  void print_usb () noexcept;

} // namespace rpi3b::lan
