/*
 * usb/usb_link.hpp -- the USB device, for the capstone: the DWC2 core behind
 * the Pi 4's USB-C socket as a vendor-specific bulk gadget (the driver of
 * rpi-zero-2w/usb_test, drivers/src/usb_dwc2.cpp), with one owner: the USB
 * service thread on core 0, where its interrupt (GIC INTID 105) is routed.
 * Once the host configures the device, that thread runs the transfer
 * protocol (usb/big_transfer.hpp).
 */

#ifndef CAPSTONE_USB_USB_LINK_HPP_
#define CAPSTONE_USB_USB_LINK_HPP_

namespace capstone::usb
{
  // Power the block, reset it, take device mode, attach to the bus, start the
  // service thread. nullptr when up, else why not (QEMU: no device mode).
  const char*
  start (void);

  // The device is up (start () succeeded).
  bool
  up (void);

  // The host has configured it.
  bool
  configured (void);

  // The driver's counters and the core's registers, on the console: what the
  // core saw of the bus (bus resets, enumeration) when the host sees nothing.
  void
  diagnose (void);
} // namespace capstone::usb

#endif /* CAPSTONE_USB_USB_LINK_HPP_ */
