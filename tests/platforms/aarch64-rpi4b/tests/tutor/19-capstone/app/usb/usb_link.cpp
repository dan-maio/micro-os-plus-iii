/*
 * usb/usb_link.cpp -- see usb_link.hpp.
 */

#include "usb/usb_link.hpp"
#include "usb/big_transfer.hpp"
#include "core/config.hpp"
#include "core/threads.hpp"
#include "sdlog.hpp"
#include "tutor.hpp"

#include <bcm2711.hpp>
#include <usb_dwc2.hpp>
#include <mailbox.hpp>

#include <cstdint>

using namespace os::rtos;
using tutor::sdlog::say;

// The USB core's interrupt, handed on by the course's dispatcher
// (tutor/common/tutor.cpp: every interrupt but the second timer's).
extern "C" void
tutor_external_irq (std::uint32_t intid)
{
  if (intid == bcm::INTID_USB)
    usb_dwc2::isr ();
}

namespace capstone::usb
{
  namespace
  {
    // The service thread never returns, so its stack is static: nothing of it
    // stays on the heap.
    thread::stack::element_t s_stack[2048]; // 16 KiB
    bool s_up = false;

    void*
    service (void*)
    {
      usb_dwc2::service_thread_body (); // never returns
      return nullptr;
    }
  } // namespace

  const char*
  start (void)
  {
    usb_dwc2::set_configured_callback (big::serve, nullptr);
    const usb_dwc2::InitResult ir = usb_dwc2::init ();
    if (ir != usb_dwc2::InitResult::ok)
      return usb_dwc2::init_result_str (ir);
    // At once: the host may enumerate as soon as init () released the soft
    // disconnect, and only this thread answers it.
    threads::spawn_static ("usb", service, nullptr, prio_usb, core_usb, s_stack, sizeof (s_stack));
    s_up = true;
    return nullptr;
  }

  bool
  up (void)
  {
    return s_up;
  }

  bool
  configured (void)
  {
    return s_up && usb_dwc2::configured ();
  }

  void
  diagnose (void)
  {
    const usb_dwc2::HwInfo hw = usb_dwc2::probe_hw ();
    const volatile usb_dwc2::Debug& d = usb_dwc2::debug ();
    const usb_dwc2::RegSnapshot r = usb_dwc2::snapshot ();
    console ("  usb: snpsid %08lx hwcfg2 %08lx hwcfg3 %08lx hwcfg4 %08lx\n", static_cast<unsigned long> (hw.snpsid),
         static_cast<unsigned long> (hw.hwcfg2), static_cast<unsigned long> (hw.hwcfg3), static_cast<unsigned long> (hw.hwcfg4));
    console ("  usb: isr %lu (off core %lu), bus resets %lu, enum done %lu, setups %lu, configured %u\n",
         static_cast<unsigned long> (d.isr_calls), static_cast<unsigned long> (d.isr_offcore),
         static_cast<unsigned long> (d.usbrst), static_cast<unsigned long> (d.enumdone),
         static_cast<unsigned long> (d.setups), configured () ? 1u : 0u);
    console ("  usb: dcfg %08lx dctl %08lx dsts %08lx gintsts %08lx gintmsk %08lx gahbcfg %08lx\n",
         static_cast<unsigned long> (r.dcfg), static_cast<unsigned long> (r.dctl), static_cast<unsigned long> (r.dsts),
         static_cast<unsigned long> (r.gintsts), static_cast<unsigned long> (r.gintmsk),
         static_cast<unsigned long> (r.gahbcfg));
    console ("  usb: ep0 in %lu out %lu, last diepint0 %08lx doepint0 %08lx, in residue %lu; oep %lu iep %lu\n",
             static_cast<unsigned long> (d.ep0_in), static_cast<unsigned long> (d.ep0_out),
             static_cast<unsigned long> (d.last_diepint0), static_cast<unsigned long> (d.last_doepint0),
             static_cast<unsigned long> (d.ep0_in_residue), static_cast<unsigned long> (d.oep),
             static_cast<unsigned long> (d.iep));
    console ("  usb: %lu setups seen; the last 8 (bmRequestType request wLength), oldest first:\n",
             static_cast<unsigned long> (d.setup_idx));
    for (unsigned k = 0; k < 8; ++k)
      {
        const std::uint32_t h = d.setup_hist[(d.setup_idx + k) & 7u];
        if (h != 0)
          console ("    %02lx %02lx %lu\n", static_cast<unsigned long> (h >> 24),
                   static_cast<unsigned long> ((h >> 16) & 0xFFu), static_cast<unsigned long> (h & 0xFFFFu));
      }
    const usb_dwc2::RegSnapshot e = usb_dwc2::snapshot ();
    console ("  usb: diepctl0 %08lx dieptsiz0 %08lx doepctl0 %08lx doeptsiz0 %08lx\n",
             static_cast<unsigned long> (e.diepctl0), static_cast<unsigned long> (e.dieptsiz0),
             static_cast<unsigned long> (e.doepctl0), static_cast<unsigned long> (e.doeptsiz0));
    const auto reg = [] (std::uint32_t off) { return static_cast<unsigned long> (bcm::mmio_read (bcm::USB_BASE + off)); };
    console ("  usb: gotgctl %08lx gusbcfg %08lx grstctl %08lx pcgcctl %08lx\n", reg (usb_dwc2::reg::GOTGCTL),
             reg (usb_dwc2::reg::GUSBCFG), reg (usb_dwc2::reg::GRSTCTL), reg (usb_dwc2::reg::PCGCCTL));
    console ("  usb: ep1: doepctl %08lx doeptsiz %08lx doepint %08lx doepdma %08lx; diepctl %08lx diepint %08lx; daintmsk %08lx\n",
             reg (0xB20u), reg (0xB30u), reg (0xB28u), reg (0xB34u), reg (0x920u), reg (0x928u),
             reg (usb_dwc2::reg::DAINTMSK));
    console ("  usb: mailbox power: code %08lx state %08lx (%s alias)\n",
             static_cast<unsigned long> (mailbox::last_code ()), static_cast<unsigned long> (mailbox::last_state ()),
             mailbox::last_used_alias () ? "0xC0000000" : "plain");
  }
} // namespace capstone::usb
