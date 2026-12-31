# -----------------------------------------------------------------------------
# What this board's tests need.
#
# Which tests exist is the directory listing beside this file -- a board builds
# what it has, so there is no capability filter and no list of names to keep in
# step with the directories. This file carries only the knobs a test cannot
# state for itself.
# -----------------------------------------------------------------------------

# usb_test reaches the card through µOS++ POSIX I/O and Chan FatFs (mounted at
# /sd/ by uos_test_storage_start()); its USB gadget is
# micro-os-plus::devices-usb (board_test_libs below).
list (APPEND UOS_TESTS_STORAGE usb_test)

# smp-wake-test measures where and how soon a woken thread runs: an emulator
# with one host thread per CPU does not give those times.
list (APPEND BOARD_TEST_HWD_ONLY smp-wake-test)

# Per-test -D flags, carried over from the per-test Makefiles.
function (board_test_defines _app _out)
  set (_d "")
  if (_app STREQUAL "usb_test")
    # usb_test's own blink pattern: LED_BLINKS blinks of LED_ON_MS lit and
    # LED_OFF_MS dark, then LED_GAP_MS dark, repeating. Which GPIO that is
    # belongs to the board, so LED_PIN is set for every test, not here.
    list (APPEND _d LED_BLINKS=3 LED_ON_MS=40 LED_OFF_MS=40
                    LED_GAP_MS=300 USB_FORCE_FS)
  elseif (_app STREQUAL "cmsis-os-validator")
    # The validator is Cortex-M code. For its image only, the board (the
    # Zero 2 W's sources, boards/rpi-zero-2w/src/) maps a "no cycle counter"
    # page where it probes the DWT (mmu.cpp), and routes Mailbox 1, its
    # stand-in for NVIC IRQ 0, to its handler (rtos/port_isr.cpp). Every other
    # test's image is unchanged.
    list (APPEND _d UOS_CMSIS_OS_VALIDATOR)
  endif ()
  set (${_out} "${_d}" PARENT_SCOPE)
endfunction ()

# -----------------------------------------------------------------------------
# The harness suites (mutex-stress, rtos-apis, cmsis-os-validator) are no
# longer here: they are upstream's, built by the tests' builder from
# tests/sources/<suite>/ (the platform's UOS_TESTS_SUITES), with the
# validator's board glue in platforms/<P>/src/cmsis-os-validator-support.cpp.

function (board_test_libs _app _out)
  if (_app STREQUAL "usb_test")
    set (${_out} micro-os-plus::devices-usb PARENT_SCOPE)
  elseif (_app STREQUAL "eth-net" OR _app STREQUAL "eth-tcp-server")
    set (${_out} aarch64-rpi3b-eth PARENT_SCOPE)
  else ()
    set (${_out} "" PARENT_SCOPE)
  endif ()
endfunction ()

# -----------------------------------------------------------------------------
# The Ethernet tests (eth-net, eth-tcp-server): the board's own net/ (a polled
# DWC2 USB host, the SMSC LAN9514 driver behind it, and the lwIP glue shared
# with aarch64-rpi4b), lwIP under tests/third_party/lwip. The net/ folder is
# this platform's, not the Zero 2 W's (UOS_BOARD_SRC_DIR): the Zero 2 W has
# no Ethernet.
set (_eth_tests eth-net eth-tcp-server)
# The SD card through µOS++ POSIX I/O and Chan FatFs, as above.
list (APPEND UOS_TESTS_STORAGE ${_eth_tests})

# Nothing network-specific is in the repository: pass it at configure time,
#   cmake ... -D ETH_TEST_STATIC_IP=192.168.1.74/24
set (ETH_TEST_STATIC_IP "" CACHE STRING "eth tests: static a.b.c.d/len instead of DHCP")
set (ETH_TEST_GATEWAY "" CACHE STRING "eth tests: gateway to ping (default: from DHCP)")
set (ETH_TEST_PEER "" CACHE STRING "eth-net: optional second host to ping")
set (ETH_TCP_WAIT_S "60" CACHE STRING "eth-tcp-server: seconds to wait for a client")

set (_eth_net_dir "${CMAKE_SOURCE_DIR}/platforms/aarch64-rpi3b/net/src")
set (_eth_lwip_dir "${CMAKE_SOURCE_DIR}/third_party/lwip/src")

if (NOT TARGET aarch64-rpi3b-eth)
  file (GLOB _eth_sources CONFIGURE_DEPENDS
        "${_eth_net_dir}/*.cpp"
        "${_eth_lwip_dir}/core/*.c"
        "${_eth_lwip_dir}/core/ipv4/*.c"
        "${_eth_lwip_dir}/netif/*.c")
  add_library (aarch64-rpi3b-eth INTERFACE)
  target_sources (aarch64-rpi3b-eth INTERFACE ${_eth_sources})
  target_include_directories (aarch64-rpi3b-eth INTERFACE
                              "${_eth_net_dir}"
                              "${_eth_lwip_dir}/include")
  target_compile_definitions (aarch64-rpi3b-eth INTERFACE
                              "ETH_TEST_STATIC_IP=\"${ETH_TEST_STATIC_IP}\""
                              "ETH_TEST_GATEWAY=\"${ETH_TEST_GATEWAY}\""
                              "ETH_TEST_PEER=\"${ETH_TEST_PEER}\""
                              "ETH_TCP_WAIT_S=${ETH_TCP_WAIT_S}")
endif ()
