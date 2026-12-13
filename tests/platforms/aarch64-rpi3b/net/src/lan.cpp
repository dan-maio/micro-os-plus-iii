// lan.cpp - the Raspberry Pi 3 B Ethernet (SMSC LAN9514) over USB.
//
// Register map, vendor requests and frame headers from the SMSC LAN9514
// datasheet; the PHY registers are the IEEE 802.3 clause 22 set.

#include "lan.hpp"

#include "platform.hpp"
#include "usb_host.hpp"

#include <mailbox.hpp>

#include <cstdio>
#include <cstring>

namespace rpi3b::lan
{
  namespace
  {
    // --- USB identity ----------------------------------------------------------

    constexpr std::uint16_t kVendorSmsc = 0x0424;
    constexpr std::uint16_t kProductEthernet = 0xEC00;

    // Vendor requests.
    constexpr std::uint8_t kWriteRegister = 0xA0;
    constexpr std::uint8_t kReadRegister = 0xA1;

    // --- System control and status registers -------------------------------------

    constexpr std::uint16_t ID_REV = 0x00;
    constexpr std::uint16_t INT_STS = 0x08;
    constexpr std::uint16_t TX_CFG = 0x10;
    constexpr std::uint16_t HW_CFG = 0x14;
    constexpr std::uint16_t PM_CTRL = 0x20;
    constexpr std::uint16_t LED_GPIO_CFG = 0x24;
    constexpr std::uint16_t AFC_CFG = 0x2C;
    constexpr std::uint16_t BURST_CAP = 0x38;
    constexpr std::uint16_t BULK_IN_DLY = 0x6C;
    // MAC registers.
    constexpr std::uint16_t MAC_CR = 0x100;
    constexpr std::uint16_t ADDRH = 0x104;
    constexpr std::uint16_t ADDRL = 0x108;
    constexpr std::uint16_t MII_ADDR = 0x114;
    constexpr std::uint16_t MII_DATA = 0x118;
    constexpr std::uint16_t FLOW = 0x11C;
    constexpr std::uint16_t COE_CR = 0x130;

    constexpr std::uint32_t TX_CFG_ON = 1u << 2;
    constexpr std::uint32_t HW_CFG_LRST = 1u << 3;
    constexpr std::uint32_t HW_CFG_BIR = 1u << 12;
    constexpr std::uint32_t PM_CTRL_PHY_RST = 1u << 4;
    // Speed, link and duplex LEDs on.
    constexpr std::uint32_t LED_GPIO_CFG_LEDS
        = (1u << 24) | (1u << 20) | (1u << 16);
    constexpr std::uint32_t MAC_CR_RXEN = 1u << 2;
    constexpr std::uint32_t MAC_CR_TXEN = 1u << 3;
    constexpr std::uint32_t MAC_CR_FDPX = 1u << 20;
    constexpr std::uint32_t MAC_CR_LOOPBK = 1u << 21;
    constexpr std::uint32_t MII_BUSY = 1u << 0;
    constexpr std::uint32_t MII_WRITE = 1u << 1;

    // Transmit command words, in front of every frame.
    constexpr std::uint32_t TX_CMD_A_FIRST_SEG = 1u << 13;
    constexpr std::uint32_t TX_CMD_A_LAST_SEG = 1u << 12;
    // Receive status word, in front of every received frame.
    constexpr std::uint32_t RX_STS_ES = 1u << 15;
    constexpr unsigned RX_STS_FL_SHIFT = 16;
    constexpr std::uint32_t RX_STS_FL_MASK = 0x3FFFu;

    // --- PHY (MII address 1) -------------------------------------------------------

    constexpr unsigned kPhy = 1;
    constexpr unsigned BMCR = 0;
    constexpr unsigned BMSR = 1;
    constexpr unsigned PHYSID1 = 2;
    constexpr unsigned PHYSID2 = 3;
    constexpr unsigned ANAR = 4;
    constexpr unsigned ANLPAR = 5;
    constexpr unsigned PHY_SPECIAL = 31;

    constexpr std::uint16_t BMCR_RESET = 1u << 15;
    constexpr std::uint16_t BMCR_LOOPBACK = 1u << 14;
    constexpr std::uint16_t BMCR_SPEED100 = 1u << 13;
    constexpr std::uint16_t BMCR_ANENABLE = 1u << 12;
    constexpr std::uint16_t BMCR_ANRESTART = 1u << 9;
    constexpr std::uint16_t BMCR_FULLDPLX = 1u << 8;
    constexpr std::uint16_t BMSR_LSTATUS = 1u << 2;
    // 802.3 selector, 10/100 half and full, symmetric and asymmetric pause.
    constexpr std::uint16_t ANAR_ALL = 0x0001 | 0x01E0 | 0x0C00;

    // --- State -----------------------------------------------------------------------

    usb::device* g_dev = nullptr;
    usb::endpoint g_in{};
    usb::endpoint g_out{};

    mac_address g_address{};
    const char* g_address_source = "local";
    std::uint32_t g_id_rev = 0;
    std::uint32_t g_phy_id = 0;

    bool g_linked = false;
    unsigned g_speed = 0;
    bool g_full = false;
    std::uint32_t g_last_link_check = 0;

    receive_handler g_rx_handler = nullptr;
    link_handler g_link_handler = nullptr;
    statistics g_stats{};

    // Transmit staging: two command words, then the frame.
    alignas (64) std::uint8_t g_tx[1536 + 8];

    // One bulk IN transfer: a whole number of 512-byte packets, larger than
    // a status word plus the largest frame.
    constexpr std::size_t kRxTransfer = 2048;

    // --- Register access ---------------------------------------------------------------

    bool
    read_reg (std::uint16_t index, std::uint32_t& value) noexcept
    {
      std::uint8_t b[4]{};
      const int r = usb::control (*g_dev, 0xC0, kReadRegister, 0, index, b, 4);
      if (r != 4)
        {
          return false;
        }
      value = static_cast<std::uint32_t> (b[0] | (b[1] << 8) | (b[2] << 16)
                                          | (b[3] << 24));
      return true;
    }

    bool
    write_reg (std::uint16_t index, std::uint32_t value) noexcept
    {
      std::uint8_t b[4] = { static_cast<std::uint8_t> (value),
                            static_cast<std::uint8_t> (value >> 8),
                            static_cast<std::uint8_t> (value >> 16),
                            static_cast<std::uint8_t> (value >> 24) };
      return usb::control (*g_dev, 0x40, kWriteRegister, 0, index, b, 4) == 4;
    }

    std::uint32_t
    rd (std::uint16_t index) noexcept
    {
      std::uint32_t v = 0;
      (void)read_reg (index, v);
      return v;
    }

    bool
    wait_reg_clear (std::uint16_t index, std::uint32_t bits,
                    std::uint32_t timeout_ms) noexcept
    {
      const std::uint32_t start = platform::millis ();
      do
        {
          std::uint32_t v = 0;
          if (read_reg (index, v) && (v & bits) == 0)
            {
              return true;
            }
          platform::delay_us (1000);
        }
      while (platform::millis () - start < timeout_ms);
      return false;
    }

    // --- MII -----------------------------------------------------------------------------

    bool
    mdio_read (unsigned reg, std::uint16_t& value) noexcept
    {
      if (!wait_reg_clear (MII_ADDR, MII_BUSY, 50))
        {
          return false;
        }
      if (!write_reg (MII_ADDR, (kPhy << 11) | (reg << 6) | MII_BUSY))
        {
          return false;
        }
      if (!wait_reg_clear (MII_ADDR, MII_BUSY, 50))
        {
          return false;
        }
      std::uint32_t v = 0;
      if (!read_reg (MII_DATA, v))
        {
          return false;
        }
      value = static_cast<std::uint16_t> (v);
      return true;
    }

    bool
    mdio_write (unsigned reg, std::uint16_t value) noexcept
    {
      if (!wait_reg_clear (MII_ADDR, MII_BUSY, 50))
        {
          return false;
        }
      if (!write_reg (MII_DATA, value))
        {
          return false;
        }
      if (!write_reg (MII_ADDR,
                      (kPhy << 11) | (reg << 6) | MII_WRITE | MII_BUSY))
        {
          return false;
        }
      return wait_reg_clear (MII_ADDR, MII_BUSY, 50);
    }

    std::uint16_t
    mdio (unsigned reg) noexcept
    {
      std::uint16_t v = 0;
      (void)mdio_read (reg, v);
      return v;
    }

    // --- MAC address ---------------------------------------------------------------------

    void
    read_firmware_address () noexcept
    {
      // The firmware knows the board's address; property tag 0x00010003,
      // "get board MAC address".
      alignas (16) static std::uint32_t request[8];
      request[0] = sizeof (request);
      request[1] = 0;
      request[2] = 0x00010003u;
      request[3] = 6;
      request[4] = 0;
      request[5] = 0;
      request[6] = 0;
      request[7] = 0;
      if (mailbox::property_call (request)
          && request[1] == mailbox::kRespSuccess)
        {
          std::memcpy (g_address.data (), &request[5], g_address.size ());
          bool zero = true;
          for (const std::uint8_t byte : g_address)
            {
              zero = zero && byte == 0;
            }
          if (!zero)
            {
              g_address_source = "firmware";
              return;
            }
        }
      // A locally administered address, so the test can still run.
      g_address = { 0x02, 0x52, 0x50, 0x49, 0x33, 0x42 };
      g_address_source = "local";
    }

    // --- Link ------------------------------------------------------------------------------

    void
    start_autonegotiation () noexcept
    {
      (void)mdio_write (ANAR, ANAR_ALL);
      (void)mdio_write (BMCR, BMCR_ANENABLE | BMCR_ANRESTART);
    }

    void
    update_link () noexcept
    {
      // The link bit latches low: the second read is the current state.
      (void)mdio (BMSR);
      const bool up = (mdio (BMSR) & BMSR_LSTATUS) != 0;
      if (up == g_linked)
        {
          return;
        }
      g_linked = up;
      ++g_stats.link_changes;
      if (up)
        {
          const std::uint16_t common = mdio (ANAR) & mdio (ANLPAR);
          if ((common & 0x0100u) != 0)
            {
              g_speed = 100;
              g_full = true;
            }
          else if ((common & 0x0080u) != 0)
            {
              g_speed = 100;
              g_full = false;
            }
          else if ((common & 0x0040u) != 0)
            {
              g_speed = 10;
              g_full = true;
            }
          else
            {
              g_speed = 10;
              g_full = false;
            }
          std::uint32_t mac_cr = rd (MAC_CR);
          mac_cr = g_full ? (mac_cr | MAC_CR_FDPX) : (mac_cr & ~MAC_CR_FDPX);
          (void)write_reg (MAC_CR, mac_cr);
          // Pause frames only make sense in full duplex.
          (void)write_reg (FLOW, g_full ? 0xFFFF0002u : 0u);
        }
      else
        {
          g_speed = 0;
          g_full = false;
        }
      if (g_link_handler != nullptr)
        {
          g_link_handler (up);
        }
    }

    // --- Receive -----------------------------------------------------------------------------

    bool
    arm_receive () noexcept
    {
      return usb::bulk_in_start (*g_dev, g_in, kRxTransfer);
    }

    // One bulk IN transfer may carry several frames, each behind its status
    // word and padded to a multiple of four bytes.
    void
    deliver (const std::uint8_t* data, std::size_t length) noexcept
    {
      std::size_t i = 0;
      while (i + 4 <= length)
        {
          const std::uint32_t status
              = static_cast<std::uint32_t> (data[i] | (data[i + 1] << 8)
                                            | (data[i + 2] << 16)
                                            | (data[i + 3] << 24));
          i += 4;
          const std::size_t frame_length
              = (status >> RX_STS_FL_SHIFT) & RX_STS_FL_MASK;
          if (frame_length < 4 || i + frame_length > length)
            {
              ++g_stats.rx_errors;
              return;
            }
          if ((status & RX_STS_ES) != 0)
            {
              ++g_stats.rx_errors;
            }
          else
            {
              ++g_stats.rx_frames;
              if (g_rx_handler != nullptr)
                {
                  // Without the FCS.
                  g_rx_handler ({ data + i, frame_length - 4 });
                }
            }
          i += (frame_length + 3u) & ~3u;
        }
    }

    // Wait up to `ms` for one received frame, without delivering it; for
    // the loopback test. True when one arrived equal to `expected`.
    bool
    receive_match (std::span<const std::uint8_t> expected,
                   std::uint32_t ms) noexcept
    {
      const std::uint32_t start = platform::millis ();
      while (platform::millis () - start < ms)
        {
          const int r = usb::bulk_in_poll (g_in);
          if (r == usb::in_pending)
            {
              platform::delay_us (100);
              continue;
            }
          const std::uint8_t* d = usb::bulk_in_data ();
          bool match = false;
          if (r >= 4 + static_cast<int> (expected.size ()))
            {
              match = std::memcmp (d + 4, expected.data (), expected.size ())
                      == 0;
            }
          (void)arm_receive ();
          if (match)
            {
              return true;
            }
        }
      return false;
    }

  } // namespace

  // --- Public ------------------------------------------------------------------------------

  bool
  start () noexcept
  {
    g_dev = nullptr;
    g_linked = false;
    g_speed = 0;
    g_full = false;
    g_stats = statistics{};

    kprintf ("[LAN] starting the USB host (DWC2) ...\n");
    if (!usb::start ())
      {
        usb::print_state ();
        return false;
      }
    const auto& info = usb::info ();
    kprintf ("[LAN] DWC2 %08x, root port %s speed\n",
             static_cast<unsigned> (info.snpsid),
             info.root_speed == usb::speed::high   ? "high"
             : info.root_speed == usb::speed::full ? "full"
                                                   : "low");
    const int n = usb::enumerate_all ();
    kprintf ("[LAN] %d USB device(s) enumerated\n", n);

    g_dev = usb::find (kVendorSmsc, kProductEthernet);
    if (g_dev == nullptr)
      {
        kprintf ("[LAN] no LAN9514 Ethernet controller (0424:ec00)\n");
        return false;
      }
    if (!usb::find_endpoint (*g_dev, 2, true, g_in)
        || !usb::find_endpoint (*g_dev, 2, false, g_out))
      {
        kprintf ("[LAN] the Ethernet controller has no bulk endpoints\n");
        g_dev = nullptr;
        return false;
      }
    kprintf ("[LAN] bulk IN %02x (%u), bulk OUT %02x (%u)\n", g_in.address,
             g_in.size, g_out.address, g_out.size);

    if (!read_reg (ID_REV, g_id_rev))
      {
        kprintf ("[LAN] ID_REV read failed\n");
        g_dev = nullptr;
        return false;
      }

    // Lite reset of the whole controller, then of the PHY.
    (void)write_reg (HW_CFG, rd (HW_CFG) | HW_CFG_LRST);
    if (!wait_reg_clear (HW_CFG, HW_CFG_LRST, 1000))
      {
        kprintf ("[LAN] lite reset timed out\n");
        g_dev = nullptr;
        return false;
      }
    (void)write_reg (PM_CTRL, rd (PM_CTRL) | PM_CTRL_PHY_RST);
    if (!wait_reg_clear (PM_CTRL, PM_CTRL_PHY_RST, 1000))
      {
        kprintf ("[LAN] PHY reset timed out\n");
        g_dev = nullptr;
        return false;
      }

    read_firmware_address ();
    (void)write_reg (ADDRL, static_cast<std::uint32_t> (
                                g_address[0] | (g_address[1] << 8)
                                | (g_address[2] << 16) | (g_address[3] << 24)));
    (void)write_reg (ADDRH, static_cast<std::uint32_t> (g_address[4]
                                                        | (g_address[5] << 8)));

    // One frame per bulk IN transfer, NAK while nothing has arrived.
    (void)write_reg (BURST_CAP, 0);
    (void)write_reg (BULK_IN_DLY, 0x2000);
    (void)write_reg (HW_CFG, rd (HW_CFG) | HW_CFG_BIR);
    (void)write_reg (INT_STS, 0xFFFFFFFFu);
    (void)write_reg (LED_GPIO_CFG, LED_GPIO_CFG_LEDS);
    (void)write_reg (AFC_CFG, 0x00F830A1u);
    (void)write_reg (COE_CR, 0);

    const std::uint16_t id1 = mdio (PHYSID1);
    const std::uint16_t id2 = mdio (PHYSID2);
    g_phy_id = (static_cast<std::uint32_t> (id1) << 16) | id2;
    if (id1 == 0 || id1 == 0xFFFF)
      {
        kprintf ("[LAN] the PHY does not answer (id %08x)\n",
                 static_cast<unsigned> (g_phy_id));
        g_dev = nullptr;
        return false;
      }
    (void)mdio_write (BMCR, BMCR_RESET);
    for (int i = 0; i < 100 && (mdio (BMCR) & BMCR_RESET) != 0; ++i)
      {
        platform::delay_us (1000);
      }
    start_autonegotiation ();

    (void)write_reg (MAC_CR, MAC_CR_TXEN | MAC_CR_RXEN);
    (void)write_reg (TX_CFG, TX_CFG_ON);

    if (!arm_receive ())
      {
        kprintf ("[LAN] cannot arm the receive endpoint\n");
        g_dev = nullptr;
        return false;
      }
    g_last_link_check = platform::millis ();
    return true;
  }

  void
  poll () noexcept
  {
    if (g_dev == nullptr)
      {
        return;
      }
    // Every received transfer is delivered, then the endpoint re-armed.
    for (int round = 0; round < 8; ++round)
      {
        const int r = usb::bulk_in_poll (g_in);
        if (r == usb::in_pending)
          {
            break;
          }
        if (r > 0)
          {
            deliver (usb::bulk_in_data (), static_cast<std::size_t> (r));
          }
        else if (r < 0)
          {
            ++g_stats.rx_errors;
          }
        (void)arm_receive ();
      }

    const std::uint32_t now = platform::millis ();
    if (now - g_last_link_check >= 250u)
      {
        g_last_link_check = now;
        update_link ();
      }
  }

  bool
  send_ethernet (std::span<const std::uint8_t> frame) noexcept
  {
    if (g_dev == nullptr || frame.size () > sizeof (g_tx) - 8
        || frame.empty ())
      {
        ++g_stats.tx_errors;
        return false;
      }
    const std::uint32_t len = static_cast<std::uint32_t> (frame.size ());
    const std::uint32_t a = len | TX_CMD_A_FIRST_SEG | TX_CMD_A_LAST_SEG;
    const std::uint32_t b = len;
    std::memcpy (&g_tx[0], &a, 4);
    std::memcpy (&g_tx[4], &b, 4);
    std::memcpy (&g_tx[8], frame.data (), frame.size ());
    const int r = usb::bulk_out (*g_dev, g_out, g_tx, frame.size () + 8);
    if (r < 0)
      {
        ++g_stats.tx_errors;
        return false;
      }
    ++g_stats.tx_frames;
    return true;
  }

  void
  set_receive_handler (receive_handler handler) noexcept
  {
    g_rx_handler = handler;
  }

  void
  set_link_handler (link_handler handler) noexcept
  {
    g_link_handler = handler;
  }

  const mac_address&
  address () noexcept
  {
    return g_address;
  }

  bool
  linked () noexcept
  {
    return g_linked;
  }

  unsigned
  speed () noexcept
  {
    return g_speed;
  }

  bool
  full_duplex () noexcept
  {
    return g_full;
  }

  std::uint32_t
  phy_id () noexcept
  {
    return g_phy_id;
  }

  std::uint32_t
  version () noexcept
  {
    return g_id_rev;
  }

  const char*
  address_source () noexcept
  {
    return g_address_source;
  }

  const statistics&
  stats () noexcept
  {
    return g_stats;
  }

  bool
  loopback_test (bool through_phy) noexcept
  {
    if (g_dev == nullptr || g_linked)
      {
        return false;
      }
    const std::uint32_t mac_cr = rd (MAC_CR);
    if (through_phy)
      {
        (void)mdio_write (BMCR, BMCR_LOOPBACK | BMCR_SPEED100
                                    | BMCR_FULLDPLX);
        (void)write_reg (MAC_CR, mac_cr | MAC_CR_FDPX);
      }
    else
      {
        (void)write_reg (MAC_CR, mac_cr | MAC_CR_LOOPBK | MAC_CR_FDPX);
      }
    platform::delay_us (20000);

    // A broadcast frame of a local type, from our own address.
    std::uint8_t frame[64]{};
    std::memset (frame, 0xFF, 6);
    std::memcpy (frame + 6, g_address.data (), 6);
    frame[12] = 0x88;
    frame[13] = 0xB5;
    for (std::size_t i = 14; i < sizeof (frame); ++i)
      {
        frame[i] = static_cast<std::uint8_t> (i * 7u);
      }
    bool ok = send_ethernet ({ frame, sizeof (frame) });
    ok = ok && receive_match ({ frame, sizeof (frame) }, 200);

    (void)write_reg (MAC_CR, mac_cr);
    if (through_phy)
      {
        (void)mdio_write (BMCR, 0);
      }
    start_autonegotiation ();
    return ok;
  }

  void
  renegotiate (bool) noexcept
  {
    if (g_dev != nullptr)
      {
        start_autonegotiation ();
      }
  }

  void
  phy_summary (char* text, std::size_t size) noexcept
  {
    if (g_dev == nullptr)
      {
        std::snprintf (text, size, "no controller");
        return;
      }
    std::snprintf (text, size, "BMSR %04x ANAR %04x LPA %04x SPC %04x",
                   mdio (BMSR), mdio (ANAR), mdio (ANLPAR),
                   mdio (PHY_SPECIAL));
  }

  void
  print_phy () noexcept
  {
    if (g_dev == nullptr)
      {
        return;
      }
    kprintf ("[LAN] PHY: BMCR %04x BMSR %04x ID %08x ANAR %04x LPA %04x "
             "SPECIAL %04x\n",
             mdio (BMCR), mdio (BMSR), static_cast<unsigned> (g_phy_id),
             mdio (ANAR), mdio (ANLPAR), mdio (PHY_SPECIAL));
    kprintf ("[LAN] MAC_CR %08x HW_CFG %08x TX_CFG %08x\n",
             static_cast<unsigned> (rd (MAC_CR)),
             static_cast<unsigned> (rd (HW_CFG)),
             static_cast<unsigned> (rd (TX_CFG)));
  }

  void
  print_usb () noexcept
  {
    usb::print_state ();
    for (int i = 0; i < usb::device_count (); ++i)
      {
        const usb::device* d = usb::device_at (i);
        kprintf ("[USB] device %u: %04x:%04x class %02x\n", d->address,
                 d->vendor, d->product, d->device_class);
      }
  }

} // namespace rpi3b::lan
