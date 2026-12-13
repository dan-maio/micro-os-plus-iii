// usb_host.hpp - a small polled USB host for the BCM2837's DWC2 core.
//
// Just enough host to reach the Raspberry Pi 3 B's on-board Ethernet: the
// SMSC LAN9514 is a USB 2.0 hub whose port 1 is wired to its own Ethernet
// controller, both high speed, both always connected. So: the root port,
// one hub, high-speed devices behind it (no split transactions), control
// and bulk transfers, no interrupts, no isochronous, no power management.
//
// The core runs in host mode with its internal (buffer) DMA, as the gadget
// driver of micro-os-plus-iii-devices-bcm283x does in device mode: every
// buffer handed to the core is in RAM, 64-byte aligned, cleaned before the
// core reads it and invalidated before the CPU reads what the core wrote,
// and given to the core through the VideoCore's uncached bus alias
// (0xC0000000), the only view of RAM that the ARM's cache maintenance
// reaches.
//
// Polled: a transfer is started on a channel and its completion is read
// from the channel's interrupt register; the core's interrupt line is never
// enabled. Channel 0 carries the control transfers and the bulk OUT
// transfers, one at a time; channel 1 is left armed on one bulk IN endpoint
// (the Ethernet's receive endpoint), so received frames wait in the core
// while the CPU does other work. In buffer DMA mode the core retries NAKed
// non-periodic transactions by itself.
//
// Not thread-safe: every call comes from the one network thread.

#pragma once

#include <cstddef>
#include <cstdint>

namespace rpi3b::usb
{
  /// USB speeds, as the root port and the hub report them.
  enum class speed : std::uint8_t
  {
    high = 0,
    full = 1,
    low = 2,
  };

  /// One enumerated device.
  struct device
  {
    std::uint8_t address{ 0 };
    usb::speed speed{ usb::speed::high };
    std::uint16_t ep0_size{ 64 };
    std::uint16_t vendor{ 0 };
    std::uint16_t product{ 0 };
    std::uint8_t device_class{ 0 };
    std::uint8_t configuration{ 0 };
    /// The first configuration descriptor, whole (interfaces, endpoints).
    std::uint8_t config[256]{};
    std::uint16_t config_length{ 0 };
  };

  /// One endpoint of a device, found in its configuration descriptor.
  struct endpoint
  {
    std::uint8_t address{ 0 }; ///< with bit 7 set for IN
    std::uint8_t type{ 0 };    ///< 0 control, 1 iso, 2 bulk, 3 interrupt
    std::uint16_t size{ 0 };   ///< wMaxPacketSize
    std::uint8_t toggle{ 0 };  ///< next data PID: 0 DATA0, 2 DATA1
  };

  /// Results of a transfer; non-negative values are byte counts.
  enum : int
  {
    err_timeout = -1,
    err_stall = -2,
    err_transaction = -3,
    err_babble = -4,
    err_ahb = -5,
    err_toggle = -6,
    err_halted = -7,
    err_argument = -8,
    /// bulk_in_poll(): nothing received yet, the channel is still armed.
    in_pending = -100,
  };

  /// What start() found, for the bring-up log.
  struct core_info
  {
    std::uint32_t snpsid{ 0 };
    std::uint32_t hwcfg2{ 0 };
    std::uint32_t hprt{ 0 };
    bool powered{ false };
    bool host_mode{ false };
    bool connected{ false };
    bool enabled{ false };
    usb::speed root_speed{ usb::speed::high };
  };

  /// Power the core, reset it, run it as a host, power and reset the root
  /// port. True when a device is connected and the port is enabled.
  [[nodiscard]] bool start () noexcept;

  [[nodiscard]] const core_info& info () noexcept;

  /// Enumerate the device on the root port as address 1. When it is a hub,
  /// power its ports and enumerate the high-speed devices on them, from
  /// address 2 up. Returns how many devices were enumerated.
  int enumerate_all () noexcept;

  /// The enumerated devices (index 0 is the root port's).
  [[nodiscard]] int device_count () noexcept;
  [[nodiscard]] device* device_at (int index) noexcept;

  /// The first enumerated device with this vendor and product, or nullptr.
  [[nodiscard]] device* find (std::uint16_t vendor,
                              std::uint16_t product) noexcept;

  /// The first endpoint of `type` and direction (IN when `in`) in the
  /// device's configuration; false when there is none.
  [[nodiscard]] bool find_endpoint (const device& dev, std::uint8_t type,
                                    bool in, endpoint& ep) noexcept;

  /// A control transfer on endpoint 0. `data` is read (OUT) or written (IN,
  /// bit 7 of `request_type`), at most 512 bytes. Returns the bytes of the
  /// data stage, or an err_ value.
  int control (const device& dev, std::uint8_t request_type,
               std::uint8_t request, std::uint16_t value,
               std::uint16_t index, void* data,
               std::uint16_t length) noexcept;

  /// A bulk OUT transfer of `length` bytes (at most 4096), blocking until
  /// the device has taken them. Returns `length` or an err_ value.
  int bulk_out (const device& dev, endpoint& ep, const void* data,
                std::size_t length) noexcept;

  /// Arm channel 1 to receive up to `capacity` bytes (a multiple of the
  /// endpoint's packet size, at most 4096) from a bulk IN endpoint into the
  /// driver's own buffer.
  bool bulk_in_start (const device& dev, endpoint& ep,
                      std::size_t capacity) noexcept;

  /// After bulk_in_start(): in_pending while nothing has arrived; else the
  /// bytes received (now in bulk_in_data()), or an err_ value. Either way
  /// the channel is then idle again and must be re-armed.
  int bulk_in_poll (endpoint& ep) noexcept;

  [[nodiscard]] const std::uint8_t* bulk_in_data () noexcept;

  /// Stop the armed bulk IN transfer, if any.
  void bulk_in_cancel () noexcept;

  /// The text of an err_ value.
  [[nodiscard]] const char* error_text (int code) noexcept;

  /// Print the core's and the root port's state on the console.
  void print_state () noexcept;

} // namespace rpi3b::usb
