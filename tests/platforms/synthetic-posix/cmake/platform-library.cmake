# -----------------------------------------------------------------------------
# DO NOT EDIT! Automatically generated from build-helper/templates.
#
# This file is part of the µOS++ project (https://micro-os-plus.github.io/).
# Copyright (c) 2022-2025 Liviu Ionescu. All rights reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose is hereby granted, under the terms of the MIT license.
#
# If a copy of the license was not distributed with this file, it can be
# obtained from https://opensource.org/licenses/mit.
#
# -----------------------------------------------------------------------------

# Create the platform specific library.

# -----------------------------------------------------------------------------

message (
  VERBOSE
  "Including tests/platforms/${PLATFORM_NAME}/cmake/platform-library.cmake..."
)

# -----------------------------------------------------------------------------

# Validate.
if (NOT DEFINED xpack_platform_compile_definition)
  message (
    FATAL_ERROR
      "Define xpack_platform_compile_definition in platforms/${PLATFORM_NAME}/cmake/dependencies-folders.cmake"
  )
endif ()

# -----------------------------------------------------------------------------

# Compute RPATH.
if (CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  # On non-Windows, get the actual libraries paths by asking the compiler.
  execute_process (
    COMMAND node "${CMAKE_SOURCE_DIR}/scripts/get-libraries-paths.mjs"
            ${CMAKE_CXX_COMPILER}
    OUTPUT_VARIABLE cxx_library_path
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )

  set (rpath_options_list)

  if (NOT "${cxx_library_path}" STREQUAL "")
    string (REPLACE ":" ";" cxx_library_path_list ${cxx_library_path})

    cmake_path (GET CMAKE_CXX_COMPILER FILENAME cxx_filename)
    message (STATUS "${cxx_filename} RPATH_LIST: ${cxx_library_path}")

    foreach (RPATH IN LISTS cxx_library_path_list)
      cmake_path (SET normalized_path NORMALIZE ${RPATH})
      list (APPEND rpath_options_list "-Wl,-rpath,${normalized_path}")
      list (APPEND rpath_options_list "-L${normalized_path}")
    endforeach ()
  endif ()
endif ()

# -----------------------------------------------------------------------------

# Define the platform library.
# -----------------------------------------------------------------------------
# The board: the POSIX host, OS_NCPU host threads standing in for cores. Its
# facts were the port's test/boards/native/board.cmake; the port is now
# architecture only, and the board is this platform's, code included: the
# console, the LED and the secondary-CPU release are in include/ and src/
# beside this platform's own code, as upstream's platforms keep theirs.
#
# No -mcpu (the host compiler targets the host), no linker script (the host
# toolchain links with its own) and no QEMU image (the host IS the machine).

set (BOARD "native" CACHE STRING "The port's test folder for this board")

# The one board fact that can honestly be changed from the command line:
# the "silicon" is a thread count. -DNCPU=1 builds the suite single-core.
set (NCPU 4 CACHE STRING "Host threads acting as CPUs")
set (UOS_BOARD_NCPU ${NCPU})

# `sdcard`: the host file back-end below is a block device the SD tests can
# reach. Not `usb-device`: nothing here can be a USB gadget.
set (UOS_BOARD_CAPS smp sdcard led)
# The host-file card as a µOS++ POSIX I/O block device (sd::block_device of
# micro-os-plus-iii-devices-storage), with no file system of its own: what the
# portable storage tests (UOS_TESTS_STORAGE) link, under @xpack-3rd-party/chan-fatfs.
set (UOS_BOARD_SD_POSIX micro-os-plus::devices-hostfile-sd
                        micro-os-plus::devices-storage-posix)
set (UOS_BOARD_SRC_DIR "${CMAKE_SOURCE_DIR}/platforms/${PLATFORM_NAME}")

add_library (board-native-interface INTERFACE EXCLUDE_FROM_ALL)
target_include_directories (board-native-interface INTERFACE
  "${UOS_BOARD_SRC_DIR}/include"
)
# The board's sources; not the test start-up (platform-support.cpp and the
# <suite>-support.cpp files), which the tests' builder adds where it belongs.
file (GLOB _board_sources CONFIGURE_DEPENDS "${UOS_BOARD_SRC_DIR}/src/*.cpp")
list (FILTER _board_sources EXCLUDE REGEX "/[a-z0-9-]*support\\.cpp$")
target_sources (board-native-interface INTERFACE ${_board_sources})
target_compile_definitions (board-native-interface INTERFACE
  # No CPU count in the text: a test may build at another count than the
  # board's (mutex-stress builds at 1); port::scheduler::greeting() prints
  # OS_NCPU, which is per test.
  "PORT_GREETING=\"µOS++ POSIX synthetic host (host threads as CPUs)\""
)
# macOS: every test on libucontext (OS_INCLUDE_LIBUCONTEXT), as upstream's
# native tests are. With the system ucontext, the SMP tests fail on Apple
# Silicon (the stack check fails at the first switch), and only the suites
# that already used libucontext passed there. Set on the board, which every
# native test links, so the test, the kernel and the port see the same
# definition.
if (APPLE OR UOS_TEST_FORCE_LIBUCONTEXT)
  target_compile_definitions (board-native-interface INTERFACE
    "OS_INCLUDE_LIBUCONTEXT="
  )
  if (CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    set (_uos_libucontext_target xpack-3rd-party::libucontext-x86)
  elseif (CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
    set (_uos_libucontext_target xpack-3rd-party::libucontext-arm64)
  else ()
    set (_uos_libucontext_target xpack-3rd-party::libucontext-x86)
  endif ()
  target_link_libraries (board-native-interface INTERFACE
    ${_uos_libucontext_target}
  )
endif ()
add_library (micro-os-plus::board ALIAS board-native-interface)

# -----------------------------------------------------------------------------
add_library (platform-native-interface INTERFACE EXCLUDE_FROM_ALL)

target_include_directories (platform-native-interface INTERFACE "include")

target_sources (platform-native-interface INTERFACE # None.
)

target_compile_definitions (
  platform-native-interface
  INTERFACE
    "${xpack_platform_compile_definition}"
    # Full POSIX conformance:
    # https://pubs.opengroup.org/onlinepubs/9699919799/basedefs/V1_chap02.html#tag_02_01_03
    _POSIX_C_SOURCE=200809L
    # _LIBCPP_DISABLE_VISIBILITY_ANNOTATIONS
)

set (
  xpack_platform_common_options
  -Werror
  # Apple clang 13 does not support -Wunused-but-set-variable
  # $<$<PLATFORM_ID:Darwin>:-Wno-unknown-warning-option>
  $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-unknown-warning-option>
  $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-documentation>
  $<$<PLATFORM_ID:Darwin>:-Wno-missing-include-dirs>
)

if ("${CMAKE_SYSTEM_NAME}" STREQUAL "Windows")
  list (APPEND xpack_platform_common_options
        $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-used-but-marked-unused>
  )
endif ()

# https://cmake.org/cmake/help/v3.20/variable/CMAKE_LANG_COMPILER_ID.html
# message("${CMAKE_C_COMPILER_ID} ${CMAKE_SYSTEM_NAME}
# ${CMAKE_SYSTEM_PROCESSOR}") Unfortunatelly in a container it shows aarch64
# instead of armv7l.

# -flto seems ok now with clang too, but on Linux it requires -fuse-ld=lld
list (APPEND xpack_platform_common_options
      $<$<CONFIG:Release,MinSizeRel>:-flto>
)

# Possible workaround for the bug in recent CLT for Ventura 13.6. However it is
# preferable to downgrade to CLT 14.3.1.
# https://download.developer.apple.com/Developer_Tools/Command_Line_Tools_for_Xcode_14.3.1/Command_Line_Tools_for_Xcode_14.3.1.dmg

# 0  0x104d87f43  __assert_rtn + 64 1  0x104c89f43
# ld::AtomPlacement::findAtom(unsigned char, unsigned long long,
# ld::AtomPlacement::AtomLoc const*&, long long&) const + 1411 2  0x104ca6431
# ld::InputFiles::SliceParser::parseObjectFile(mach_o::Header const*) const +
# 19745 3  0x104cb6b71  ld::InputFiles::parseAllFiles(void (ld::AtomFile const*)
# block_pointer)::$_7::operator()(unsigned long, ld::FileInfo const&) const +
# 657 4  0x7ff806725066  _dispatch_client_callout2 + 8 5  0x7ff806736e09
# _dispatch_apply_invoke + 213 6  0x7ff806725033  _dispatch_client_callout + 8 7
# 0x7ff8067350f6  _dispatch_root_queue_drain + 683 8  0x7ff806735768
# _dispatch_worker_thread2 + 170 9  0x7ff8068c2c0f  _pthread_wqthread + 257 ld:
# Assertion failed: (resultIndex < sectData.atoms.size()), function findAtom,
# file Relocations.cpp, line 1336. collect2: error: ld returned 1 exit status
list (APPEND xpack_platform_common_options
      $<$<AND:$<C_COMPILER_ID:GNU>,$<PLATFORM_ID:Darwin>>:-no-pie>
)

if ("${CMAKE_C_COMPILER_ID}" STREQUAL "Clang")
  # https://libcxx.llvm.org/UsingLibcxx.html
  list (APPEND xpack_platform_common_options
        $<$<COMPILE_LANGUAGE:CXX>:-stdlib=libc++>
  )
endif ()

# With clang 12 & CLT 14.3.1:
# /Library/Developer/CommandLineTools/SDKs/MacOSX14.0.sdk/usr/include/c++/v1/cstdlib:144:9:
# error: no member named 'at_quick_exit' in the global namespace using
# ::at_quick_exit _LIBCPP_USING_IF_EXISTS; ~~^
# /Library/Developer/CommandLineTools/SDKs/MacOSX14.0.sdk/usr/include/c++/v1/cstdlib:145:9:
# error: no member named 'quick_exit' in the global namespace using ::quick_exit
# _LIBCPP_USING_IF_EXISTS; ~~^ 2 errors generated.
target_compile_options (
  platform-native-interface INTERFACE ${xpack_platform_common_options}
)

# On macOS, GCC 11 gets confused. dyld[72401]: Symbol not found:
# (__ZNKSt3_V214error_category10_M_messageB5cxx11Ei)
target_link_options (
  platform-native-interface
  INTERFACE
  # When `-flto` is used, the compile options must be passed to the linker too.
  ${xpack_platform_common_options}
  # -v
  # On Windows configuring the path to access the compiler DLLs is tedious, it
  # is much easier to build everything static.
  $<$<PLATFORM_ID:Windows>:-static>
  # Once -rpath is configured properly, there is no need for statics.
  # $<$<AND:$<C_COMPILER_ID:GNU>,$<PLATFORM_ID:Darwin>>:-static-libgcc>
  # $<$<AND:$<C_COMPILER_ID:GNU>,$<PLATFORM_ID:Darwin>>:-static-libstdc++>
  $<$<PLATFORM_ID:Darwin>:-Wl,-dead_strip>
  $<$<PLATFORM_ID:Linux,Windows>:-Wl,--gc-sections>
  $<$<PLATFORM_ID:Linux,Darwin>:${rpath_options_list}>
)

if ("${CMAKE_C_COMPILER_ID}" STREQUAL "Clang")
  # https://clang.llvm.org/docs/Toolchain.html#compiler-runtime
  target_link_options (
    platform-native-interface INTERFACE -rtlib=compiler-rt
    $<$<PLATFORM_ID:Linux>:-lunwind>
    $<$<PLATFORM_ID:Linux,Darwin>:-fuse-ld=lld>
  )
endif ()

target_link_libraries (
  platform-native-interface INTERFACE micro-os-plus::posix-arch micro-os-plus::board
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (platform-native-interface)
endif ()

# -----------------------------------------------------------------------------

# Aliases.
add_library (micro-os-plus::platform ALIAS platform-native-interface)
message (VERBOSE "> micro-os-plus::platform -> platform-native-interface")

# -----------------------------------------------------------------------------
