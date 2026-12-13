# The WeAct ESP32-C6-A's own tests (one folder per test), built by the
# harness' board-tests/ beside the suites.
#
# board-basics: no kernel -- the board alone, with the port's start-up, trap
# entry and kernel-free runtime (micro-os-plus::riscv-bare).
set (BOARD_TEST_NO_KERNEL board-basics)

# The port's generic RISC-V tests, shared with the Milk-V Duo and the
# qemu-riscv32 platform: each folder here is a relative symlink to
# micro-os-plus-iii/tests/platforms/riscv-milkv-duo/tests/<test>, so there is
# one copy of each. Left out: mmu-test (Sv39, RV64 only), smp-test-nested
# (the Duo's PLIC) and the Duo's USB tests.
#
# smp-mat-test is a local copy (N = 300 -> 250, B = 50 -> 25): its input
# matrix is in flash and its one work matrix in the 441 KiB SRAM window of
# linker-flash.ld.

# The board builds with -Werror (the flags of the Makefile in esp32-c6/); the
# shared tests were written for flags without it. Their three warnings are
# turned off for them only, the sources are not changed.
function (board_test_options _app _out)
  if (_app STREQUAL "sc-test-ko")
    set (${_out} -Wno-volatile PARENT_SCOPE)
  elseif (_app STREQUAL "smp_test0")
    set (${_out} -Wno-format-truncation PARENT_SCOPE)
  elseif (_app STREQUAL "smp-test1")
    set (${_out} -Wno-unused-but-set-variable PARENT_SCOPE)
  else ()
    set (${_out} "" PARENT_SCOPE)
  endif ()
endfunction ()

# -----------------------------------------------------------------------------
# wifi-scan, wifi-echo: Espressif's Wi-Fi libraries on µOS++, and fs-test's
# FatFs -- the device package's support (micro-os-plus-iii-devices-esp32,
# cmake/esp32c6-wifi.cmake), built from the ESP-IDF files in the package
# (third_party/esp-idf); nothing comes from an ESP-IDF installation.
# include()d here, where the test executables are defined: the ESP-IDF
# sources' compile options are per source file. Hardware images only.
include ("${UOS_ESP32_DEVICES_DIR}/cmake/esp32c6-wifi.cmake")
list (APPEND BOARD_TEST_HWD_ONLY wifi-scan wifi-echo)

# wifi-echo's own C file uses lwIP's API.
set (_echo_dir "${CMAKE_CURRENT_LIST_DIR}/wifi-echo")
set_source_files_properties ("${_echo_dir}/echo.c" PROPERTIES
  COMPILE_OPTIONS "-I${_echo_dir};${ESP32C6_NET_C_OPTIONS}")
# The network's name and password (git-ignored), for both Wi-Fi tests.
set (_wifi_test_dir "${CMAKE_CURRENT_LIST_DIR}/wifi-scan")

set (_wifi_apps wifi-scan wifi-echo)

# -----------------------------------------------------------------------------
# fs-test: ChaN's FatFs (R0.16, ESP-IDF's copy in the device package,
# compiled unchanged) on the flash's second half (0x500000..0x7FFFFF). ff.h
# includes "ffconf.h" from its own folder first -- in ESP-IDF's tree,
# ESP-IDF's FreeRTOS configuration -- so ff.c, ff.h and diskio.h are copied
# next to the test's ffconf.h.
list (APPEND BOARD_TEST_HWD_ONLY fs-test)
set (_fatfs_dir "${CMAKE_CURRENT_BINARY_DIR}/fs-test-fatfs")
foreach (_f IN ITEMS ff.c ff.h diskio.h)
  configure_file ("${ESP32C6_FATFS_SRC_DIR}/${_f}" "${_fatfs_dir}/${_f}"
                  COPYONLY)
endforeach ()
configure_file ("${CMAKE_CURRENT_LIST_DIR}/fs-test/ffconf.h"
                "${_fatfs_dir}/ffconf.h" COPYONLY)
set (_fatfs_sources "${_fatfs_dir}/ff.c")
set_source_files_properties (${_fatfs_sources} PROPERTIES
  COMPILE_OPTIONS "-I${_fatfs_dir};-std=gnu17;-Wno-error;-w")

function (board_test_sources _app _out)
  if (_app STREQUAL "wifi-scan")
    set (${_out} ${ESP32C6_WIFI_C_SOURCES} ${ESP32C6_WIFI_CPP_SOURCES}
         PARENT_SCOPE)
  elseif (_app STREQUAL "wifi-echo")
    set (${_out} ${ESP32C6_WIFI_C_SOURCES} ${ESP32C6_WIFI_CPP_SOURCES}
         ${ESP32C6_NET_C_SOURCES} "${_echo_dir}/echo.c" PARENT_SCOPE)
  elseif (_app STREQUAL "fs-test")
    set (${_out} ${_fatfs_sources} PARENT_SCOPE)
  else ()
    set (${_out} "" PARENT_SCOPE)
  endif ()
endfunction ()

function (board_test_includes _app _out)
  if (_app IN_LIST _wifi_apps)
    # wifi-glue.h (the package's adapter) and the (git-ignored)
    # wifi-credentials.h (tests/wifi-scan).
    set (${_out} "${ESP32C6_WIFI_DIR}" "${_wifi_test_dir}" PARENT_SCOPE)
  elseif (_app STREQUAL "fs-test")
    # ff.h, diskio.h and ffconf.h, together.
    set (${_out} "${_fatfs_dir}" PARENT_SCOPE)
  else ()
    set (${_out} "" PARENT_SCOPE)
  endif ()
endfunction ()

function (board_test_defines _app _out)
  # None: every test runs at 160 MHz (board.cpp), wifi-scan included.
  set (${_out} "" PARENT_SCOPE)
endfunction ()

function (board_test_linker _app _out)
  if (_app IN_LIST _wifi_apps)
    set (${_out} "${ESP32C6_LINKER_DIR}/linker-wifi.ld" PARENT_SCOPE)
  elseif (_app STREQUAL "smp-mat-test")
    # The input matrix in flash, the larger SRAM window for the work matrix.
    set (${_out} "${ESP32C6_LINKER_DIR}/linker-flash.ld" PARENT_SCOPE)
  else ()
    set (${_out} "" PARENT_SCOPE)
  endif ()
endfunction ()

function (board_test_libs _app _out)
  if (_app IN_LIST _wifi_apps)
    set (${_out} ${ESP32C6_WIFI_LINK_OPTIONS} PARENT_SCOPE)
  else ()
    set (${_out} "" PARENT_SCOPE)
  endif ()
endfunction ()
