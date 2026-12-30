/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2015-2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

#ifndef CMSIS_PLUS_SEMIHOSTING_H_
#define CMSIS_PLUS_SEMIHOSTING_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <stdint.h>

// ----------------------------------------------------------------------------

#if defined(__cplusplus)
extern "C"
{
#endif // defined(__cplusplus)

  // --------------------------------------------------------------------------

  // Semihosting operations.
  enum OperationNumber
  {
    // Regular operations
    SEMIHOSTING_EnterSVC = 0x17,
    SEMIHOSTING_ReportException = 0x18,
    SEMIHOSTING_SYS_CLOSE = 0x02,
    SEMIHOSTING_SYS_CLOCK = 0x10,
    SEMIHOSTING_SYS_ELAPSED = 0x30,
    SEMIHOSTING_SYS_ERRNO = 0x13,
    SEMIHOSTING_SYS_FLEN = 0x0C,
    SEMIHOSTING_SYS_GET_CMDLINE = 0x15,
    SEMIHOSTING_SYS_HEAPINFO = 0x16,
    SEMIHOSTING_SYS_ISERROR = 0x08,
    SEMIHOSTING_SYS_ISTTY = 0x09,
    SEMIHOSTING_SYS_OPEN = 0x01,
    SEMIHOSTING_SYS_READ = 0x06,
    SEMIHOSTING_SYS_READC = 0x07,
    SEMIHOSTING_SYS_REMOVE = 0x0E,
    SEMIHOSTING_SYS_RENAME = 0x0F,
    SEMIHOSTING_SYS_SEEK = 0x0A,
    SEMIHOSTING_SYS_SYSTEM = 0x12,
    SEMIHOSTING_SYS_TICKFREQ = 0x31,
    SEMIHOSTING_SYS_TIME = 0x11,
    SEMIHOSTING_SYS_TMPNAM = 0x0D,
    SEMIHOSTING_SYS_WRITE = 0x05,
    SEMIHOSTING_SYS_WRITEC = 0x03,
    SEMIHOSTING_SYS_WRITE0 = 0x04,

    // Codes returned by SEMIHOSTING_ReportException
    ADP_Stopped_ApplicationExit = ((2 << 16) + 38),
    ADP_Stopped_RunTimeError = ((2 << 16) + 35),

  };

  // ----------------------------------------------------------------------------

  // The trap, the only part which depends on the instruction set. It does not
  // depend on the architecture port, or on the RTOS.

#if defined(__arm__) // A32 and T32, all the profiles.

// SWI numbers and reason codes for RDI (Angel) monitors.
#define AngelSWI_ARM 0x123456
#ifdef __thumb__
#define AngelSWI 0xAB
#else
#define AngelSWI AngelSWI_ARM
#endif
// For thumb only architectures (Cortex-M) use the BKPT instruction
// instead of SWI.
#if defined(__ARM_ARCH_PROFILE) && (__ARM_ARCH_PROFILE == 'M')
#define AngelSWIInsn "bkpt"
#define AngelSWIAsm bkpt
#else
#define AngelSWIInsn "swi"
#define AngelSWIAsm swi
#endif

// The trap instruction is a property of the debugger, not of the CPU:
// for example OpenOCD `cortex_a` targets expect the SVC trap, while
// `aarch64` targets (also used for ARMv8 cores running AArch32 code)
// expect HLT. Define SEMIHOST_TRAP_HLT to select the HLT trap (A32
// HLT #0xF000, T32 HLT #0x3C). HLT is UNDEFINED on ARMv7-A, and does not
// exist on M-profile cores, which always use BKPT #0xAB.
#if defined(SEMIHOST_TRAP_HLT) && defined(__ARM_ARCH_PROFILE) \
    && (__ARM_ARCH_PROFILE == 'M')
#error "SEMIHOST_TRAP_HLT is not available on M-profile cores, which use BKPT."
#endif

#if defined(OS_DEBUG_SEMIHOSTING_FAULTS)
// Testing the local semihosting handler cannot use another BKPT, since this
// configuration cannot trigger HaedFault exceptions while the debugger is
// connected, so we use an illegal op code, that will trigger an
// UsageFault exception.
#define AngelSWITestFault "setend be"
#define AngelSWITestFaultOpCode (0xB658)
#endif

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

  // The parameter blocks are arrays of elements with the size of a register,
  // and the results have the same size.
  static inline intptr_t __attribute__ ((always_inline))
  call_host (int reason, void* arg)
  {
    intptr_t value;
    __asm__ volatile (

        " mov r0, %[rsn]  \n"
        " mov r1, %[arg]  \n"
#if defined(OS_DEBUG_SEMIHOSTING_FAULTS)
        " " AngelSWITestFault " \n"
#elif defined(SEMIHOST_TRAP_HLT)
    // Use the encoding of the current instruction set; switching to
    // `.arm` here would leave the following instructions in A32.
#if defined(__thumb__)
        " .inst.n 0xBABC \n" // T32 HLT #0x3C
#else
        " .inst 0xE10F0070 \n" // A32 HLT #0xF000
#endif
#else
        " " AngelSWIInsn " %[swi] \n"
#endif
        " mov %[val], r0"

        : [val] "=r"(value) /* Outputs */
        : [rsn] "r"(reason), [arg] "r"(arg), [swi] "i"(AngelSWI) /* Inputs */
        : "r0", "r1", "r2", "r3", "ip", "lr", "memory", "cc"
        // Clobbers r0 and r1, and lr if in supervisor mode
    );

    // Accordingly to page 13-77 of ARM DUI 0040D other registers
    // can also be clobbered. Some memory positions may also be
    // changed by a system call, so they should not be kept in
    // registers. Note: we are assuming the manual is right and
    // Angel is respecting the APCS.
    return value;
  }

#pragma GCC diagnostic pop

#elif defined(__aarch64__)
  // The trap is HLT #0xF000, with the operation in X0, and the block in X1.
  static inline int __attribute__ ((always_inline))
  call_host (int reason, void* arg)
  {
    register uint64_t x0 __asm__ ("x0") = (uint64_t)(int64_t)reason;
    register void* x1 __asm__ ("x1") = arg;
    __asm__ volatile ("hlt #0xf000" : "+r"(x0) : "r"(x1) : "memory");
    return (int)x0;
  }
#elif defined(__riscv)
  // The trap is the uncompressed sequence SLLI/EBREAK/SRAI, with the operation
  // in A0, and the block in A1; the three instructions must not be compressed,
  // since the debugger recognises them by their 32-bit encodings.
  static inline int __attribute__ ((always_inline))
  call_host (int reason, void* arg)
  {
    register long a0 __asm__ ("a0") = (long)reason;
    register void* a1 __asm__ ("a1") = arg;
    __asm__ volatile (".option push      \n"
                      ".option norvc     \n"
                      "slli x0, x0, 0x1f \n"
                      "ebreak            \n"
                      "srai x0, x0, 7    \n"
                      ".option pop       \n"
                      : "+r"(a0)
                      : "r"(a1)
                      : "memory");
    return (int)a0;
  }
#else
#error "Semihosting is not yet implemented for this architecture."
#endif // defined(__arm__)

  // --------------------------------------------------------------------------

  // Function used in _exit() to return the status code as Angel exception.
  static inline void __attribute__ ((always_inline, noreturn))
  report_exception (int reason)
  {
#if (__SIZEOF_POINTER__ > 4)
    // On the 64-bit architectures the operation receives the address of a
    // block, with the reason, and a subcode, which is the exit code for
    // ADP_Stopped_ApplicationExit, and is ignored for the other reasons.
    uintptr_t block[2] = { (uintptr_t)reason, 0 };
    call_host (SEMIHOSTING_ReportException, (void*)block);
#else
  // On the 32-bit ones it receives the reason directly.
  call_host (SEMIHOSTING_ReportException, (void*)reason);
#endif // (__SIZEOF_POINTER__ > 4)

    for (;;)
      ;
  }

  // --------------------------------------------------------------------------

  /**
   * @brief The results of `os_semihosting_emulate_call()`.
   *
   * @details
   * They tell the exception handler how to continue.
   */
  typedef enum os_semihosting_call_e
  {
    /** @brief Not emulated; the handler must process it as a fault. */
    os_semihosting_call_unknown = 0,
    /** @brief Emulated; return the result, and skip the trap. */
    os_semihosting_call_emulated = 1,
    /** @brief The application ended; the handler must reset the core. */
    os_semihosting_call_terminate = 2
  } os_semihosting_call_t;

  /**
   * @brief Emulate a semihosting call, when there is no debugger.
   *
   * @param [in] operation The semihosting operation.
   * @param [in] parameter The parameter; for most of the operations, the
   *  address of the parameter block.
   * @param [in,out] result The address of the result register; it is not
   *  written by the operations which do not have a result.
   * @return What the handler must do next.
   *
   * @details
   * It allows the applications built with semihosting to run without a
   * debugger. It is called by the exception handlers of the ports, which
   * recognise the trap, read the registers of the interrupted code, and,
   * if the call is emulated, write the result, and skip the trap. The
   * output is discarded, the input is empty, and only the standard files
   * can be opened.
   *
   * It is available only when semihosting is used, for the system calls
   * (`OS_USE_SEMIHOSTING_SYSCALLS`), or for the trace output
   * (`OS_USE_TRACE_SEMIHOSTING_STDOUT`, `OS_USE_TRACE_SEMIHOSTING_DEBUG`),
   * and emulates only the operations used by these configurations.
   */
  os_semihosting_call_t
  os_semihosting_emulate_call (uintptr_t operation, uintptr_t parameter,
                               uintptr_t* result);

  // --------------------------------------------------------------------------

#if defined(__cplusplus)
}
#endif // defined(__cplusplus)

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_SEMIHOSTING_H_ */
