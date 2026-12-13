// ----------------------------------------------------------------------------
// The WeAct ESP32-C6-A (Espressif ESP32-C6, one HP RV32IMAC core) harness
// platform.
//
// The suites' os-app-config.h include this file. Nothing Cortex-M is
// available here. The kernel's critical sections are mstatus.MIE (the port's
// CLINT path); __disable_irq/__enable_irq, which Cortex-M test code calls
// directly, are the same bit. The CMSIS-RTOS validator's "NVIC IRQ 0" is the
// port's software interrupt line 0, on the CLINT's MSIP (soft-irq.cpp).
// ----------------------------------------------------------------------------

#ifndef PLATFORM_RISCV_ESP32C6_WEACT_PLATFORM_H_
#define PLATFORM_RISCV_ESP32C6_WEACT_PLATFORM_H_

#if defined(__riscv) && !defined(__disable_irq)
static inline void
__disable_irq (void)
{
  __asm__ volatile("csrci mstatus, 8" ::: "memory");
}

static inline void
__enable_irq (void)
{
  __asm__ volatile("csrsi mstatus, 8" ::: "memory");
}
#endif

#endif /* PLATFORM_RISCV_ESP32C6_WEACT_PLATFORM_H_ */
