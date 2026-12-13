// The WeAct ESP32-C6-A's support for upstream's "cmsis-os-validator" suite
// (ARM's CMSIS-RTOS v1 validator). The tests' builder links it into that
// suite only (platforms/<P>/src/<suite>-support.cpp); the board library
// leaves *support.cpp out.
//
// The validator raises "NVIC IRQ 0" with NVIC_SetPendingIRQ() to call the
// RTOS from an interrupt. On this board's CLINT path the NVIC_* calls are the
// port's software interrupt lines on MSIP (soft-irq.cpp); line 0 runs the
// validator's DEF_IRQHandler(), as on the Pico 2.

extern "C" void DEF_IRQHandler (void);

extern "C" void
riscv_soft_irq_handler (unsigned line)
{
  if (line == 0)
    {
      DEF_IRQHandler ();
    }
}
