# -----------------------------------------------------------------------------
# What this board's tests need.
#
# Which tests exist is the directory listing beside this file -- a board builds
# what it has, so there is no capability filter and no list of names to keep in
# step with the directories. This file carries only the knobs a test cannot
# state for itself.
# -----------------------------------------------------------------------------

# The board tests that use the SD card through µOS++ POSIX I/O and Chan FatFs
# (the card as /dev/sd, mounted at /sd/ by uos_test_storage_start()).
list (APPEND UOS_TESTS_STORAGE smp-shapes-test usb_big_test
      tutor-16-sd-card-1cpu tutor-16-sd-card-4cpu
      tutor-19-capstone-1cpu tutor-19-capstone-4cpu
      tutor-21-network-1cpu tutor-21-network-4cpu)

# The DWC2 USB device driver (micro-os-plus-iii-devices-bcm283x
# drivers/aarch64/src/usb_dwc2.cpp, its BCM2711 build:
# the core at USB_BASE, its interrupt INTID 105), for the one test that uses
# the USB-C socket's gadget. Not in the board's device set: no other test
# links it.
if (NOT TARGET aarch64-rpi4b-usb)
  add_library (aarch64-rpi4b-usb INTERFACE)
  target_sources (aarch64-rpi4b-usb INTERFACE
                  "${UOS_DEVICES_BCM283X_ROOT}/drivers/aarch64/src/usb_dwc2.cpp")
endif ()

# smp-wake-test measures where and how soon a woken thread runs: an emulator
# with one host thread per CPU does not give those times.
list (APPEND BOARD_TEST_HWD_ONLY smp-wake-test)

# Per-test -D flags, carried over from the per-test Makefiles.
function (board_test_defines _app _out)
  set (_d "")
  if (_app STREQUAL "cmsis-os-validator")
    # The validator is Cortex-M code. For its image only, the board
    # (boards/rpi4b/src/) maps a "no cycle counter" page where it probes the
    # DWT (mmu.cpp), and routes SGI 1, its stand-in for NVIC IRQ 0, to its
    # handler (rtos/port_isr.cpp). Every other test's image is unchanged.
    list (APPEND _d UOS_CMSIS_OS_VALIDATOR)
  elseif (_app STREQUAL "smp_mem_test" OR _app STREQUAL "smp_mem_inter_test")
    # For its image only, the board maps the RAM above the first GB page by
    # page, every page invalid until the test maps a block it allocates
    # (boards/rpi4b/src/mmu.cpp, include/mmu_hi.hpp).
    list (APPEND _d UOS_SMP_MEM_TEST)
  elseif (_app MATCHES "^tutor-15-")
    # The tutorial's lesson 15 reads the threads' statistics: the kernel counts
    # them only when asked to.
    list (APPEND _d OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES
                    OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES)
  elseif (_app MATCHES "^tutor-20-")
    # The tutorial's lesson 20 uses the kernel's POSIX layer (pthread.h, ...).
    # The tests compile with a strict -std, so newlib shows the POSIX types
    # (sigevent, ...) only when asked to.
    # The minimum stack is the port's own (os-decls.h): the layer's types.h may
    # be read before it, and would then take 256 for PTHREAD_STACK_MIN.
    list (APPEND _d OS_INCLUDE_POSIX_LAYER _POSIX_C_SOURCE=200809L _GNU_SOURCE
                    OS_INTEGER_RTOS_MIN_STACK_SIZE_BYTES=2048)
  elseif (_app MATCHES "^tutor-(16|19)-")
    # The tutorial's SD log (tutor/common/sdlog.cpp), compiled only into the
    # lessons that use the card (UOS_TESTS_STORAGE above).
    list (APPEND _d TUTOR_SD_LOG)
    if (_app MATCHES "^tutor-19-")
      # The capstone's USB gadget: the identity usb_big_test/host/usb_test_host
      # looks for (the driver's own default, named here for its banner).
      list (APPEND _d USB_DWC2_VID=0x1d6bu USB_DWC2_PID=0x0104u)
    endif ()
  endif ()
  set (${_out} "${_d}" PARENT_SCOPE)
endfunction ()

# -----------------------------------------------------------------------------
# The harness suites (mutex-stress, rtos-apis, cmsis-os-validator) are no
# longer here: they are upstream's, built by the tests' builder from
# tests/sources/<suite>/ (the platform's UOS_TESTS_SUITES), with the
# validator's board glue in platforms/<P>/src/cmsis-os-validator-support.cpp.

function (board_test_libs _app _out)
  if (_app STREQUAL "usb_big_test" OR _app MATCHES "^tutor-19-")
    set (${_out} aarch64-rpi4b-usb PARENT_SCOPE)
  elseif (_app STREQUAL "eth-net" OR _app STREQUAL "eth-tcp-server"
          OR _app MATCHES "^tutor-21-")
    set (${_out} aarch64-rpi4b-eth PARENT_SCOPE)
  elseif (_app MATCHES "^tutor-20-")
    # The layer, and its <pthread.h>, <semaphore.h>, <time.h>, ...
    set (${_out} micro-os-plus::iii-posix-layer
                 micro-os-plus::iii-posix-layer-standard PARENT_SCOPE)
  else ()
    set (${_out} "" PARENT_SCOPE)
  endif ()
endfunction ()

# -----------------------------------------------------------------------------
# The Ethernet tests: eth-net (link, DHCP, ping, log on the SD card) and
# eth-tcp-server (TCP echo server, received stream saved on the SD card).
#
# They bring the network stack with them, as the Mango Pi Wi-Fi tests do: the
# GENET driver, the lwIP glue and the shared bring-up live under the
# platform's net/ (board support, not test code), and lwIP itself under
# tests/third_party/lwip. Both need the real controller and a cable; this
# port builds a qemu image of every test, and theirs only reports SKIP.
set (_eth_tests eth-net eth-tcp-server)
# The SD card through µOS++ POSIX I/O and Chan FatFs, as above.
list (APPEND UOS_TESTS_STORAGE ${_eth_tests})

# Nothing network-specific is in the repository: pass it at configure time,
#   cmake ... -D ETH_TEST_STATIC_IP=192.168.1.74/24
set (ETH_TEST_STATIC_IP "" CACHE STRING "eth tests: static a.b.c.d/len instead of DHCP")
set (ETH_TEST_GATEWAY "" CACHE STRING "eth tests: gateway to ping (default: from DHCP)")
set (ETH_TEST_PEER "" CACHE STRING "eth-net: optional second host to ping")
set (ETH_TCP_WAIT_S "60" CACHE STRING "eth-tcp-server: seconds to wait for a client")

set (_eth_net_dir "${UOS_BOARD_SRC_DIR}/net/src")
set (_eth_lwip_dir "${CMAKE_SOURCE_DIR}/third_party/lwip/src")

if (NOT TARGET aarch64-rpi4b-eth)
  file (GLOB _eth_sources CONFIGURE_DEPENDS
        "${_eth_net_dir}/*.cpp"
        "${_eth_lwip_dir}/core/*.c"
        "${_eth_lwip_dir}/core/ipv4/*.c"
        "${_eth_lwip_dir}/netif/*.c")
  add_library (aarch64-rpi4b-eth INTERFACE)
  target_sources (aarch64-rpi4b-eth INTERFACE ${_eth_sources})
  target_include_directories (aarch64-rpi4b-eth INTERFACE
                              "${_eth_net_dir}"
                              "${_eth_lwip_dir}/include")
  target_compile_definitions (aarch64-rpi4b-eth INTERFACE
                              "ETH_TEST_STATIC_IP=\"${ETH_TEST_STATIC_IP}\""
                              "ETH_TEST_GATEWAY=\"${ETH_TEST_GATEWAY}\""
                              "ETH_TEST_PEER=\"${ETH_TEST_PEER}\""
                              "ETH_TCP_WAIT_S=${ETH_TCP_WAIT_S}")
endif ()

# -----------------------------------------------------------------------------
# The tutorial (tutor/README.md). The capstone, lesson 19, is one application
# of many sources under app/, shared by its 1cpu/ and 4cpu/ versions.
function (board_test_sources _app _out)
  set (_s "")
  if (_app MATCHES "^tutor-19-")
    file (GLOB_RECURSE _s CONFIGURE_DEPENDS
          "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tutor/19-capstone/app/*.cpp")
  elseif (_app MATCHES "^tutor-21-")
    file (GLOB _s CONFIGURE_DEPENDS
          "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tutor/21-network/app/*.cpp")
  endif ()
  set (${_out} "${_s}" PARENT_SCOPE)
endfunction ()
function (board_test_includes _app _out)
  set (_i "")
  if (_app MATCHES "^tutor-19-")
    set (_i "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tutor/19-capstone/app")
  elseif (_app MATCHES "^tutor-21-")
    set (_i "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tutor/21-network/app")
  endif ()
  set (${_out} "${_i}" PARENT_SCOPE)
endfunction ()

# A test whose name ends in "-1cpu" is built for one CPU (OS_NCPU 1, no
# OS_USE_SMP_SCHEDULER): the single-CPU kernel, the other cores never released.
function (board_test_ncpu _app _out)
  if (_app MATCHES "-1cpu$")
    set (${_out} 1 PARENT_SCOPE)
  else ()
    set (${_out} "${UOS_BOARD_NCPU}" PARENT_SCOPE)
  endif ()
endfunction ()
