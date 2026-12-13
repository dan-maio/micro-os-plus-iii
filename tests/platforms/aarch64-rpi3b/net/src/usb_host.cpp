// usb_host.cpp - a small polled USB host for the BCM2837's DWC2 core.
//
// The register layout and the host programming model are those of the
// Synopsys DesignWare USB 2.0 OTG core (DWC2), as used in buffer DMA mode.
// The FIFO sizes are those Linux gives this core on the BCM2835 family
// (host_rx_fifo_size 774, host_nperio_tx_fifo_size 256,
// host_perio_tx_fifo_size 512 words). The hub requests follow chapter 11 of
// the USB 2.0 specification.

#include "usb_host.hpp"

#include "platform.hpp"

#include <bcm2837.hpp>
#include <mailbox.hpp>

#include <cstring>

namespace rpi3b::usb
{
  namespace
  {
    // --- Registers (offsets from bcm::USB_BASE) ----------------------------

    namespace reg
    {
      constexpr std::uint32_t GAHBCFG = 0x008;
      constexpr std::uint32_t GUSBCFG = 0x00C;
      constexpr std::uint32_t GRSTCTL = 0x010;
      constexpr std::uint32_t GINTSTS = 0x014;
      constexpr std::uint32_t GINTMSK = 0x018;
      constexpr std::uint32_t GRXFSIZ = 0x024;
      constexpr std::uint32_t GNPTXFSIZ = 0x028;
      constexpr std::uint32_t GSNPSID = 0x040;
      constexpr std::uint32_t GHWCFG2 = 0x048;
      constexpr std::uint32_t HPTXFSIZ = 0x100;
      constexpr std::uint32_t HCFG = 0x400;
      constexpr std::uint32_t HAINTMSK = 0x418;
      constexpr std::uint32_t HPRT = 0x440;
      constexpr std::uint32_t PCGCCTL = 0xE00;

      constexpr std::uint32_t
      HCCHAR (unsigned n)
      {
        return 0x500 + 0x20 * n;
      }
      constexpr std::uint32_t
      HCSPLT (unsigned n)
      {
        return 0x504 + 0x20 * n;
      }
      constexpr std::uint32_t
      HCINT (unsigned n)
      {
        return 0x508 + 0x20 * n;
      }
      constexpr std::uint32_t
      HCINTMSK (unsigned n)
      {
        return 0x50C + 0x20 * n;
      }
      constexpr std::uint32_t
      HCTSIZ (unsigned n)
      {
        return 0x510 + 0x20 * n;
      }
      constexpr std::uint32_t
      HCDMA (unsigned n)
      {
        return 0x514 + 0x20 * n;
      }
    } // namespace reg

    // GRSTCTL
    constexpr std::uint32_t CSRST = 1u << 0;
    constexpr std::uint32_t RXFFLSH = 1u << 4;
    constexpr std::uint32_t TXFFLSH = 1u << 5;
    constexpr std::uint32_t TXFNUM_ALL = 0x10u << 6;
    constexpr std::uint32_t AHBIDLE = 1u << 31;
    // GUSBCFG
    constexpr std::uint32_t TRDT_MASK = 0xFu << 10;
    constexpr std::uint32_t FHMOD = 1u << 29;
    constexpr std::uint32_t FDMOD = 1u << 30;
    // GINTSTS
    constexpr std::uint32_t CURMOD = 1u << 0;
    // GAHBCFG
    constexpr std::uint32_t DMAEN = 1u << 5;
    // HPRT
    constexpr std::uint32_t PCSTS = 1u << 0;
    constexpr std::uint32_t PCDET = 1u << 1;
    constexpr std::uint32_t PENA = 1u << 2;
    constexpr std::uint32_t PENCHNG = 1u << 3;
    constexpr std::uint32_t POCCHNG = 1u << 5;
    constexpr std::uint32_t PRST = 1u << 8;
    constexpr std::uint32_t PPWR = 1u << 12;
    constexpr unsigned PSPD_SHIFT = 17;
    // Bits of HPRT that a write of 1 clears (PENA: disables the port).
    constexpr std::uint32_t HPRT_W1C = PCDET | PENA | PENCHNG | POCCHNG;
    // HCCHAR
    constexpr unsigned EPNUM_SHIFT = 11;
    constexpr std::uint32_t EPDIR_IN = 1u << 15;
    constexpr unsigned EPTYPE_SHIFT = 18;
    constexpr unsigned MC_SHIFT = 20;
    constexpr unsigned DEVADDR_SHIFT = 22;
    constexpr std::uint32_t CHDIS = 1u << 30;
    constexpr std::uint32_t CHENA = 1u << 31;
    // HCINT
    constexpr std::uint32_t XFERCOMPL = 1u << 0;
    constexpr std::uint32_t CHHLTD = 1u << 1;
    constexpr std::uint32_t AHBERR = 1u << 2;
    constexpr std::uint32_t STALL = 1u << 3;
    constexpr std::uint32_t XACTERR = 1u << 7;
    constexpr std::uint32_t BBLERR = 1u << 8;
    constexpr std::uint32_t DATATGLERR = 1u << 10;
    // HCTSIZ
    constexpr unsigned PKTCNT_SHIFT = 19;
    constexpr unsigned PID_SHIFT = 29;
    constexpr std::uint32_t XFERSIZE_MASK = 0x7FFFFu;

    // Data PIDs, as HCTSIZ.PID codes them.
    constexpr std::uint8_t PID_DATA0 = 0;
    constexpr std::uint8_t PID_DATA1 = 2;
    constexpr std::uint8_t PID_SETUP = 3;

    constexpr std::uint8_t TYPE_CONTROL = 0;
    constexpr std::uint8_t TYPE_BULK = 2;

    constexpr unsigned CH_CONTROL = 0; // and bulk OUT
    constexpr unsigned CH_BULK_IN = 1;

    // --- MMIO ----------------------------------------------------------------

    inline std::uint32_t
    rd (std::uint32_t off) noexcept
    {
      return bcm::mmio_read (bcm::USB_BASE + off);
    }

    inline void
    wr (std::uint32_t off, std::uint32_t v) noexcept
    {
      bcm::mmio_write (bcm::USB_BASE + off, v);
    }

    bool
    wait_set (std::uint32_t off, std::uint32_t bits,
              std::uint32_t timeout_us) noexcept
    {
      const std::uint64_t until = platform::time_us () + timeout_us;
      while ((rd (off) & bits) != bits)
        {
          if (platform::time_us () > until)
            {
              return false;
            }
        }
      return true;
    }

    bool
    wait_clear (std::uint32_t off, std::uint32_t bits,
                std::uint32_t timeout_us) noexcept
    {
      const std::uint64_t until = platform::time_us () + timeout_us;
      while ((rd (off) & bits) != 0)
        {
          if (platform::time_us () > until)
            {
              return false;
            }
        }
      return true;
    }

    // HPRT without the bits a write of 1 would clear.
    inline std::uint32_t
    hprt_base () noexcept
    {
      return rd (reg::HPRT) & ~HPRT_W1C;
    }

    // --- Cache maintenance and bus addresses ---------------------------------

    constexpr std::uintptr_t kLine = 64;

    void
    dc_clean_inval (const void* p, std::size_t len) noexcept
    {
      std::uintptr_t a = reinterpret_cast<std::uintptr_t> (p) & ~(kLine - 1);
      const std::uintptr_t end = reinterpret_cast<std::uintptr_t> (p) + len;
      asm volatile ("dsb sy" ::: "memory");
      for (; a < end; a += kLine)
        {
          asm volatile ("dc civac, %0" ::"r"(a) : "memory");
        }
      asm volatile ("dsb sy" ::: "memory");
    }

    void
    dc_inval (const void* p, std::size_t len) noexcept
    {
      std::uintptr_t a = reinterpret_cast<std::uintptr_t> (p) & ~(kLine - 1);
      const std::uintptr_t end = reinterpret_cast<std::uintptr_t> (p) + len;
      asm volatile ("dsb sy" ::: "memory");
      for (; a < end; a += kLine)
        {
          asm volatile ("dc ivac, %0" ::"r"(a) : "memory");
        }
      asm volatile ("dsb sy" ::: "memory");
    }

    // The VideoCore's uncached alias of the ARM's RAM (see the file header).
    inline std::uint32_t
    bus (const void* p) noexcept
    {
      return static_cast<std::uint32_t> (reinterpret_cast<std::uintptr_t> (p))
             | 0xC0000000u;
    }

    // --- State ---------------------------------------------------------------

    alignas (64) std::uint8_t g_setup[64];
    alignas (64) std::uint8_t g_ctrl[512];
    alignas (64) std::uint8_t g_out[4096];
    alignas (64) std::uint8_t g_in[4096];

    core_info g_info{};

    constexpr int kMaxDevices = 6;
    device g_devices[kMaxDevices];
    int g_count = 0;

    // The armed bulk IN transfer.
    bool g_in_armed = false;
    std::size_t g_in_requested = 0;

    // --- Channels ------------------------------------------------------------

    void
    channel_halt (unsigned ch) noexcept
    {
      if ((rd (reg::HCCHAR (ch)) & CHENA) == 0)
        {
          return;
        }
      wr (reg::HCCHAR (ch), rd (reg::HCCHAR (ch)) | CHDIS | CHENA);
      (void)wait_set (reg::HCINT (ch), CHHLTD, 10000);
    }

    // Program a channel and enable it.
    void
    channel_start (unsigned ch, std::uint8_t address, std::uint8_t ep,
                   bool in, std::uint8_t type, std::uint16_t mps,
                   std::uint8_t pid, const void* buffer,
                   std::size_t length) noexcept
    {
      std::uint32_t packets
          = length == 0 ? 1u
                        : static_cast<std::uint32_t> ((length + mps - 1) / mps);
      wr (reg::HCINT (ch), 0xFFFFFFFFu);
      wr (reg::HCINTMSK (ch), 0x7FFu);
      wr (reg::HCSPLT (ch), 0);
      wr (reg::HCTSIZ (ch),
          (static_cast<std::uint32_t> (length) & XFERSIZE_MASK)
              | (packets << PKTCNT_SHIFT)
              | (static_cast<std::uint32_t> (pid) << PID_SHIFT));
      wr (reg::HCDMA (ch), bus (buffer));
      wr (reg::HCCHAR (ch),
          (static_cast<std::uint32_t> (mps) & 0x7FFu)
              | (static_cast<std::uint32_t> (ep & 0xF) << EPNUM_SHIFT)
              | (in ? EPDIR_IN : 0u)
              | (static_cast<std::uint32_t> (type) << EPTYPE_SHIFT)
              | (1u << MC_SHIFT)
              | (static_cast<std::uint32_t> (address & 0x7F) << DEVADDR_SHIFT)
              | CHENA);
    }

    // The result of a halted channel: bytes moved, or an err_ value.
    int
    channel_result (unsigned ch, bool in, std::size_t requested,
                    std::uint8_t* next_pid) noexcept
    {
      const std::uint32_t hcint = rd (reg::HCINT (ch));
      const std::uint32_t tsiz = rd (reg::HCTSIZ (ch));
      wr (reg::HCINT (ch), 0xFFFFFFFFu);
      if (next_pid != nullptr)
        {
          *next_pid = static_cast<std::uint8_t> ((tsiz >> PID_SHIFT) & 3u);
        }
      if ((hcint & XFERCOMPL) != 0)
        {
          if (in)
            {
              const std::size_t left = tsiz & XFERSIZE_MASK;
              return static_cast<int> (left <= requested ? requested - left
                                                         : 0);
            }
          return static_cast<int> (requested);
        }
      if ((hcint & STALL) != 0)
        {
          return err_stall;
        }
      if ((hcint & BBLERR) != 0)
        {
          return err_babble;
        }
      if ((hcint & AHBERR) != 0)
        {
          return err_ahb;
        }
      if ((hcint & DATATGLERR) != 0)
        {
          return err_toggle;
        }
      if ((hcint & XACTERR) != 0)
        {
          return err_transaction;
        }
      return err_halted;
    }

    // One blocking transfer on a channel.
    int
    transfer (unsigned ch, std::uint8_t address, std::uint8_t ep, bool in,
              std::uint8_t type, std::uint16_t mps, std::uint8_t pid,
              void* buffer, std::size_t length, std::uint32_t timeout_us,
              std::uint8_t* next_pid) noexcept
    {
      for (int attempt = 0; attempt < 3; ++attempt)
        {
          channel_start (ch, address, ep, in, type, mps, pid, buffer, length);
          if (!wait_set (reg::HCINT (ch), CHHLTD, timeout_us))
            {
              channel_halt (ch);
              wr (reg::HCINT (ch), 0xFFFFFFFFu);
              return err_timeout;
            }
          const int r = channel_result (ch, in, length, next_pid);
          if (r != err_transaction)
            {
              return r;
            }
          // A transaction error (CRC, timeout on the wire): retry.
        }
      return err_transaction;
    }

    std::uint8_t
    pid_after (std::uint8_t pid, std::size_t bytes,
               std::uint16_t mps) noexcept
    {
      std::size_t packets = bytes == 0 ? 1 : (bytes + mps - 1) / mps;
      if ((packets & 1u) != 0)
        {
          return pid == PID_DATA0 ? PID_DATA1 : PID_DATA0;
        }
      return pid;
    }

    // --- Requests --------------------------------------------------------------

    int
    get_descriptor (const device& dev, std::uint8_t type,
                    std::uint8_t index, void* data,
                    std::uint16_t length) noexcept
    {
      return control (dev, 0x80, 6,
                      static_cast<std::uint16_t> ((type << 8) | index), 0,
                      data, length);
    }

    // Enumerate the device at address 0 as `address`.
    bool
    enumerate_one (device& dev, std::uint8_t address,
                   usb::speed spd) noexcept
    {
      dev = device{};
      dev.address = 0;
      dev.speed = spd;
      dev.ep0_size = (spd == usb::speed::low) ? 8 : 64;

      std::uint8_t d[18]{};
      int r = get_descriptor (dev, 1, 0, d, 8);
      if (r < 8)
        {
          kprintf ("[USB] address 0: device descriptor failed (%s)\n",
                   r < 0 ? error_text (r) : "short");
          return false;
        }
      dev.ep0_size = d[7] != 0 ? d[7] : 8;

      r = control (dev, 0x00, 5, address, 0, nullptr, 0);
      if (r < 0)
        {
          kprintf ("[USB] SET_ADDRESS %u failed (%s)\n", address,
                   error_text (r));
          return false;
        }
      platform::delay_us (10000);
      dev.address = address;

      r = get_descriptor (dev, 1, 0, d, 18);
      if (r < 18)
        {
          kprintf ("[USB] address %u: device descriptor failed\n", address);
          return false;
        }
      dev.device_class = d[4];
      dev.vendor = static_cast<std::uint16_t> (d[8] | (d[9] << 8));
      dev.product = static_cast<std::uint16_t> (d[10] | (d[11] << 8));

      std::uint8_t c[9]{};
      r = get_descriptor (dev, 2, 0, c, 9);
      if (r < 9)
        {
          kprintf ("[USB] address %u: configuration descriptor failed\n",
                   address);
          return false;
        }
      std::uint16_t total = static_cast<std::uint16_t> (c[2] | (c[3] << 8));
      if (total > sizeof (dev.config))
        {
          total = sizeof (dev.config);
        }
      r = get_descriptor (dev, 2, 0, dev.config, total);
      if (r < 9)
        {
          return false;
        }
      dev.config_length = static_cast<std::uint16_t> (r);
      dev.configuration = dev.config[5];

      r = control (dev, 0x00, 9, dev.configuration, 0, nullptr, 0);
      if (r < 0)
        {
          kprintf ("[USB] address %u: SET_CONFIGURATION failed (%s)\n",
                   address, error_text (r));
          return false;
        }
      kprintf ("[USB] address %u: %04x:%04x class %02x, %s speed, EP0 %u\n",
               address, dev.vendor, dev.product, dev.device_class,
               spd == usb::speed::high   ? "high"
               : spd == usb::speed::full ? "full"
                                         : "low",
               dev.ep0_size);
      return true;
    }

    // Port status of a hub: wPortStatus in the low half, wPortChange in the
    // high half.
    bool
    hub_port_status (const device& hub, unsigned port,
                     std::uint32_t& status) noexcept
    {
      std::uint8_t s[4]{};
      const int r = control (hub, 0xA3, 0, 0, static_cast<std::uint16_t> (port),
                             s, 4);
      if (r < 4)
        {
          return false;
        }
      status = static_cast<std::uint32_t> (s[0] | (s[1] << 8) | (s[2] << 16)
                                           | (s[3] << 24));
      return true;
    }

    void
    hub_feature (const device& hub, bool set, std::uint16_t feature,
                 unsigned port) noexcept
    {
      (void)control (hub, 0x23, set ? 3 : 1, feature,
                     static_cast<std::uint16_t> (port), nullptr, 0);
    }

    // Port features and status bits (USB 2.0, 11.24.2).
    constexpr std::uint16_t PORT_RESET = 4;
    constexpr std::uint16_t PORT_POWER = 8;
    constexpr std::uint16_t C_PORT_CONNECTION = 16;
    constexpr std::uint16_t C_PORT_RESET = 20;
    constexpr std::uint32_t ST_CONNECTION = 1u << 0;
    constexpr std::uint32_t ST_ENABLE = 1u << 1;
    constexpr std::uint32_t ST_LOW_SPEED = 1u << 9;
    constexpr std::uint32_t ST_HIGH_SPEED = 1u << 10;
    constexpr std::uint32_t CH_RESET = 1u << (16 + 4);

    void
    enumerate_hub (const device& hub) noexcept
    {
      std::uint8_t h[16]{};
      int r = control (hub, 0xA0, 6, 0x2900, 0, h, sizeof (h));
      if (r < 7)
        {
          kprintf ("[USB] hub descriptor failed (%s)\n",
                   r < 0 ? error_text (r) : "short");
          return;
        }
      const unsigned ports = h[2];
      const unsigned power_good_ms = h[5] * 2u;
      kprintf ("[USB] hub at address %u: %u ports\n", hub.address, ports);

      for (unsigned p = 1; p <= ports; ++p)
        {
          hub_feature (hub, true, PORT_POWER, p);
        }
      platform::delay_us ((power_good_ms + 100u) * 1000u);

      for (unsigned p = 1; p <= ports && g_count < kMaxDevices; ++p)
        {
          std::uint32_t st = 0;
          if (!hub_port_status (hub, p, st) || (st & ST_CONNECTION) == 0)
            {
              continue;
            }
          hub_feature (hub, false, C_PORT_CONNECTION, p);
          hub_feature (hub, true, PORT_RESET, p);
          bool done = false;
          for (int i = 0; i < 50; ++i)
            {
              platform::delay_us (10000);
              if (hub_port_status (hub, p, st) && (st & CH_RESET) != 0)
                {
                  done = true;
                  break;
                }
            }
          hub_feature (hub, false, C_PORT_RESET, p);
          if (!done || (st & ST_ENABLE) == 0)
            {
              kprintf ("[USB] hub port %u: reset did not enable it (%08x)\n",
                       p, static_cast<unsigned> (st));
              continue;
            }
          platform::delay_us (10000);
          const usb::speed spd = (st & ST_HIGH_SPEED) != 0 ? usb::speed::high
                                 : (st & ST_LOW_SPEED) != 0 ? usb::speed::low
                                                             : usb::speed::full;
          if (spd != usb::speed::high)
            {
              // A full- or low-speed device behind a high-speed hub needs
              // split transactions, which this host does not do.
              kprintf ("[USB] hub port %u: %s-speed device skipped\n", p,
                       spd == usb::speed::full ? "full" : "low");
              continue;
            }
          device& d = g_devices[g_count];
          if (enumerate_one (d, static_cast<std::uint8_t> (g_count + 1), spd))
            {
              kprintf ("[USB] hub port %u: address %u\n", p, d.address);
              ++g_count;
            }
        }
    }

  } // namespace

  // --- Public ------------------------------------------------------------------

  const core_info&
  info () noexcept
  {
    return g_info;
  }

  bool
  start () noexcept
  {
    g_info = core_info{};
    g_count = 0;
    g_in_armed = false;

    g_info.powered = mailbox::set_power_state (mailbox::kPowerDeviceUsb, true);
    g_info.snpsid = rd (reg::GSNPSID);
    g_info.hwcfg2 = rd (reg::GHWCFG2);
    if ((g_info.snpsid & 0xFFFF0000u) != 0x4F540000u)
      {
        kprintf ("[USB] no DWC2 core (GSNPSID %08x)\n",
                 static_cast<unsigned> (g_info.snpsid));
        return false;
      }

    // No interrupts reach the CPU: everything is polled.
    wr (reg::GAHBCFG, 0);
    wr (reg::GINTMSK, 0);

    // Core soft reset.
    if (!wait_set (reg::GRSTCTL, AHBIDLE, 100000))
      {
        kprintf ("[USB] core not idle before reset\n");
        return false;
      }
    wr (reg::GRSTCTL, rd (reg::GRSTCTL) | CSRST);
    if (!wait_clear (reg::GRSTCTL, CSRST, 100000)
        || !wait_set (reg::GRSTCTL, AHBIDLE, 100000))
      {
        kprintf ("[USB] core reset timed out\n");
        return false;
      }
    platform::delay_us (100000);

    // Force host mode; the BCM2837's PHY is 8-bit UTMI+ (TRDT 9).
    std::uint32_t usbcfg = rd (reg::GUSBCFG);
    usbcfg &= ~(FDMOD | TRDT_MASK);
    usbcfg |= FHMOD | (9u << 10);
    wr (reg::GUSBCFG, usbcfg);
    platform::delay_us (50000);
    g_info.host_mode = wait_set (reg::GINTSTS, CURMOD, 100000);
    if (!g_info.host_mode)
      {
        kprintf ("[USB] the core did not enter host mode\n");
        return false;
      }

    wr (reg::PCGCCTL, 0);
    // Buffer DMA, single-beat bursts.
    wr (reg::GAHBCFG, DMAEN);
    // PHY clock 30/60 MHz (high-speed PHY), all speeds.
    wr (reg::HCFG, 0);

    // FIFOs (words), then flush them.
    wr (reg::GRXFSIZ, 774);
    wr (reg::GNPTXFSIZ, (256u << 16) | 774u);
    wr (reg::HPTXFSIZ, (512u << 16) | (774u + 256u));
    wr (reg::GRSTCTL, TXFFLSH | TXFNUM_ALL);
    (void)wait_clear (reg::GRSTCTL, TXFFLSH, 10000);
    wr (reg::GRSTCTL, RXFFLSH);
    (void)wait_clear (reg::GRSTCTL, RXFFLSH, 10000);

    // Halt every channel the firmware may have left running.
    for (unsigned ch = 0; ch < 8; ++ch)
      {
        channel_halt (ch);
        wr (reg::HCINT (ch), 0xFFFFFFFFu);
      }
    wr (reg::HAINTMSK, 0xFFu);

    // Power the root port and wait for the device to connect.
    wr (reg::HPRT, hprt_base () | PPWR);
    g_info.connected = wait_set (reg::HPRT, PCSTS, 1000000);
    if (!g_info.connected)
      {
        g_info.hprt = rd (reg::HPRT);
        kprintf ("[USB] nothing connected to the root port (HPRT %08x)\n",
                 static_cast<unsigned> (g_info.hprt));
        return false;
      }
    platform::delay_us (100000);

    // Reset the port: at least 50 ms of reset signalling.
    wr (reg::HPRT, hprt_base () | PRST);
    platform::delay_us (60000);
    wr (reg::HPRT, hprt_base () & ~PRST);
    platform::delay_us (20000);
    g_info.enabled = wait_set (reg::HPRT, PENA, 500000);
    g_info.hprt = rd (reg::HPRT);
    // Clear the change bits, keep the port enabled.
    wr (reg::HPRT, (g_info.hprt & ~PENA) | PCDET | PENCHNG | POCCHNG);
    g_info.root_speed
        = static_cast<usb::speed> ((g_info.hprt >> PSPD_SHIFT) & 3u);
    if (!g_info.enabled)
      {
        kprintf ("[USB] root port not enabled after reset (HPRT %08x)\n",
                 static_cast<unsigned> (g_info.hprt));
        return false;
      }
    platform::delay_us (20000);
    return true;
  }

  int
  enumerate_all () noexcept
  {
    g_count = 0;
    if (!enumerate_one (g_devices[0], 1, g_info.root_speed))
      {
        return 0;
      }
    g_count = 1;
    if (g_devices[0].device_class == 9)
      {
        enumerate_hub (g_devices[0]);
      }
    return g_count;
  }

  int
  device_count () noexcept
  {
    return g_count;
  }

  device*
  device_at (int index) noexcept
  {
    return (index >= 0 && index < g_count) ? &g_devices[index] : nullptr;
  }

  device*
  find (std::uint16_t vendor, std::uint16_t product) noexcept
  {
    for (int i = 0; i < g_count; ++i)
      {
        if (g_devices[i].vendor == vendor && g_devices[i].product == product)
          {
            return &g_devices[i];
          }
      }
    return nullptr;
  }

  bool
  find_endpoint (const device& dev, std::uint8_t type, bool in,
                 endpoint& ep) noexcept
  {
    std::size_t i = 0;
    while (i + 2 <= dev.config_length)
      {
        const std::uint8_t len = dev.config[i];
        if (len < 2 || i + len > dev.config_length)
          {
            break;
          }
        if (dev.config[i + 1] == 5 && len >= 7)
          {
            const std::uint8_t addr = dev.config[i + 2];
            const std::uint8_t attr = dev.config[i + 3] & 3u;
            if (attr == type && ((addr & 0x80u) != 0) == in)
              {
                ep.address = addr;
                ep.type = attr;
                ep.size = static_cast<std::uint16_t> (
                    (dev.config[i + 4] | (dev.config[i + 5] << 8)) & 0x7FF);
                ep.toggle = PID_DATA0;
                return true;
              }
          }
        i += len;
      }
    return false;
  }

  int
  control (const device& dev, std::uint8_t request_type,
           std::uint8_t request, std::uint16_t value, std::uint16_t index,
           void* data, std::uint16_t length) noexcept
  {
    if (length > sizeof (g_ctrl))
      {
        return err_argument;
      }
    const bool in = (request_type & 0x80u) != 0;
    const std::uint16_t mps = dev.ep0_size;

    // SETUP stage.
    g_setup[0] = request_type;
    g_setup[1] = request;
    g_setup[2] = static_cast<std::uint8_t> (value);
    g_setup[3] = static_cast<std::uint8_t> (value >> 8);
    g_setup[4] = static_cast<std::uint8_t> (index);
    g_setup[5] = static_cast<std::uint8_t> (index >> 8);
    g_setup[6] = static_cast<std::uint8_t> (length);
    g_setup[7] = static_cast<std::uint8_t> (length >> 8);
    dc_clean_inval (g_setup, 8);
    int r = transfer (CH_CONTROL, dev.address, 0, false, TYPE_CONTROL, mps,
                      PID_SETUP, g_setup, 8, 500000, nullptr);
    if (r < 0)
      {
        return r;
      }

    // DATA stage.
    int moved = 0;
    if (length != 0)
      {
        if (in)
          {
            // An IN transfer size is a whole number of packets.
            const std::size_t size = ((length + mps - 1) / mps) * mps;
            if (size > sizeof (g_ctrl))
              {
                return err_argument;
              }
            dc_clean_inval (g_ctrl, size);
            r = transfer (CH_CONTROL, dev.address, 0, true, TYPE_CONTROL, mps,
                          PID_DATA1, g_ctrl, size, 500000, nullptr);
            if (r < 0)
              {
                return r;
              }
            dc_inval (g_ctrl, size);
            moved = r > length ? length : r;
            std::memcpy (data, g_ctrl, static_cast<std::size_t> (moved));
          }
        else
          {
            std::memcpy (g_ctrl, data, length);
            dc_clean_inval (g_ctrl, length);
            r = transfer (CH_CONTROL, dev.address, 0, false, TYPE_CONTROL,
                          mps, PID_DATA1, g_ctrl, length, 500000, nullptr);
            if (r < 0)
              {
                return r;
              }
            moved = length;
          }
      }

    // STATUS stage: a zero-length packet the other way, DATA1.
    const bool status_in = (length == 0) || !in;
    r = transfer (CH_CONTROL, dev.address, 0, status_in, TYPE_CONTROL, mps,
                  PID_DATA1, g_ctrl, 0, 500000, nullptr);
    if (r < 0)
      {
        return r;
      }
    return moved;
  }

  int
  bulk_out (const device& dev, endpoint& ep, const void* data,
            std::size_t length) noexcept
  {
    if (length > sizeof (g_out) || ep.size == 0)
      {
        return err_argument;
      }
    std::memcpy (g_out, data, length);
    dc_clean_inval (g_out, length);
    std::uint8_t next = ep.toggle;
    const int r = transfer (CH_CONTROL, dev.address, ep.address & 0x0Fu, false,
                            TYPE_BULK, ep.size, ep.toggle, g_out, length,
                            1000000, &next);
    if (r >= 0)
      {
        ep.toggle = next;
      }
    else if (r == err_toggle)
      {
        ep.toggle = pid_after (ep.toggle, length, ep.size);
      }
    return r;
  }

  bool
  bulk_in_start (const device& dev, endpoint& ep,
                 std::size_t capacity) noexcept
  {
    if (capacity > sizeof (g_in) || ep.size == 0
        || capacity % ep.size != 0)
      {
        return false;
      }
    dc_clean_inval (g_in, capacity);
    g_in_requested = capacity;
    channel_start (CH_BULK_IN, dev.address, ep.address & 0x0Fu, true,
                   TYPE_BULK, ep.size, ep.toggle, g_in, capacity);
    g_in_armed = true;
    return true;
  }

  int
  bulk_in_poll (endpoint& ep) noexcept
  {
    if (!g_in_armed)
      {
        return err_halted;
      }
    if ((rd (reg::HCINT (CH_BULK_IN)) & CHHLTD) == 0)
      {
        return in_pending;
      }
    g_in_armed = false;
    std::uint8_t next = ep.toggle;
    const int r = channel_result (CH_BULK_IN, true, g_in_requested, &next);
    if (r >= 0)
      {
        ep.toggle = next;
        dc_inval (g_in, static_cast<std::size_t> (r));
      }
    return r;
  }

  const std::uint8_t*
  bulk_in_data () noexcept
  {
    return g_in;
  }

  void
  bulk_in_cancel () noexcept
  {
    if (g_in_armed)
      {
        channel_halt (CH_BULK_IN);
        wr (reg::HCINT (CH_BULK_IN), 0xFFFFFFFFu);
        g_in_armed = false;
      }
  }

  const char*
  error_text (int code) noexcept
  {
    switch (code)
      {
      case err_timeout:
        return "timeout";
      case err_stall:
        return "stall";
      case err_transaction:
        return "transaction error";
      case err_babble:
        return "babble";
      case err_ahb:
        return "AHB error";
      case err_toggle:
        return "data toggle error";
      case err_halted:
        return "halted";
      case err_argument:
        return "bad argument";
      default:
        return code >= 0 ? "ok" : "unknown";
      }
  }

  void
  print_state () noexcept
  {
    kprintf ("[USB] GSNPSID %08x GHWCFG2 %08x GUSBCFG %08x GINTSTS %08x "
             "HPRT %08x\n",
             static_cast<unsigned> (rd (reg::GSNPSID)),
             static_cast<unsigned> (rd (reg::GHWCFG2)),
             static_cast<unsigned> (rd (reg::GUSBCFG)),
             static_cast<unsigned> (rd (reg::GINTSTS)),
             static_cast<unsigned> (rd (reg::HPRT)));
  }

} // namespace rpi3b::usb
