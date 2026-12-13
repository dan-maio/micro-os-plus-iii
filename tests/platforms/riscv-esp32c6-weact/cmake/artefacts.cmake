# -----------------------------------------------------------------------------
# The WeAct ESP32-C6-A tests: the harness suites and this platform's own
# tests (tests/), each built as a hardware image (`hwd`) only -- QEMU does not
# model the ESP32-C6.
#
# A hardware run: Espressif's OpenOCD resets and halts the chip over its
# built-in USB Serial/JTAG (the reset stops the watchdogs), loads the image
# into SRAM, enables semihosting and starts the core at _start (0x40800000,
# the first word of linker.ld's window). The test's output reaches OpenOCD
# through semihosting (the board copies the console there); its RESULT line
# is the verdict and its semihosting SYS_EXIT ends OpenOCD.
# -----------------------------------------------------------------------------

message (VERBOSE
         "Including 'tests/platforms/${PLATFORM_NAME}/cmake/artefacts.cmake'..."
)

set (UOS_PLATFORM_DIR "${CMAKE_SOURCE_DIR}/platforms/${PLATFORM_NAME}")
set (UOS_TESTS_PORT riscv)

# The harness suites (tests/sources/<suite>) built for this board.
set (UOS_TESTS_SUITES blinky fp-switch mutex-stress instrumentation rtos-apis
                      cmsis-os-validator)

# The board-only tests: this platform's tests/ (tests.cmake and one folder per
# test).
set (UOS_TESTS_BOARD_DIR "${UOS_PLATFORM_DIR}/tests")

add_subdirectory (
  "${CMAKE_SOURCE_DIR}/board-tests" "platform-bin/port-tests/test"
)

include ("${CMAKE_SOURCE_DIR}/cmake/uos-tests-run.cmake")

# What the banner shows (src/banner.cpp): each image's test name, the build
# type and where the sources come from (`git describe` of the kernel, the
# port and this repository, read at configure time).
find_package (Git QUIET)
function (_esp32c6_git_describe _dir _out)
  set (_v "no commit yet")
  if (GIT_EXECUTABLE AND IS_DIRECTORY "${_dir}")
    execute_process (
      COMMAND "${GIT_EXECUTABLE}" -C "${_dir}" describe --always --dirty
      OUTPUT_VARIABLE _v
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET)
    if (NOT _v)
      set (_v "no commit yet")
    endif ()
  endif ()
  set (${_out} "${_v}" PARENT_SCOPE)
endfunction ()
get_filename_component (_esp32c6_kernel "${CMAKE_SOURCE_DIR}/.." ABSOLUTE)
get_filename_component (_esp32c6_port
  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-riscv" REALPATH)
get_filename_component (_esp32c6_board "${UOS_PLATFORM_DIR}" REALPATH)
_esp32c6_git_describe ("${_esp32c6_kernel}" _git_kernel)
_esp32c6_git_describe ("${_esp32c6_port}" _git_port)
_esp32c6_git_describe ("${_esp32c6_board}" _git_board)
foreach (_app IN LISTS UOS_TESTS_APPS)
  target_compile_definitions (
    "${_app}-hwd"
    PRIVATE "UOS_TEST_NAME=\"${_app}\""
            "UOS_BUILD_TYPE=\"${CMAKE_BUILD_TYPE}\""
            "UOS_GIT_KERNEL=\"${_git_kernel}\""
            "UOS_GIT_PORT=\"${_git_port}\""
            "UOS_GIT_BOARD=\"${_git_board}\"")
endforeach ()

# Espressif's OpenOCD (ESP-IDF installs it under ~/.espressif/tools); the
# xPack OpenOCD has no ESP32-C6 target.
file (GLOB _esp_openocd_candidates
      "$ENV{HOME}/.espressif/tools/openocd-esp32/*/openocd-esp32/bin/openocd")
set (_esp_openocd_default "")
if (_esp_openocd_candidates)
  # The newest version first.
  list (SORT _esp_openocd_candidates)
  list (REVERSE _esp_openocd_candidates)
  list (GET _esp_openocd_candidates 0 _esp_openocd_default)
endif ()
set (
  UOS_ESP_OPENOCD
  "${_esp_openocd_default}"
  CACHE FILEPATH "Espressif's OpenOCD (openocd-esp32); the ESP32-C6 needs it"
)
get_filename_component (_esp_dir "${UOS_ESP_OPENOCD}" DIRECTORY)
get_filename_component (_esp_dir "${_esp_dir}" DIRECTORY)
set (
  UOS_ESP_OPENOCD_SCRIPTS
  "${_esp_dir}/share/openocd/scripts"
  CACHE PATH "Espressif's OpenOCD scripts (board/esp32c6-builtin.cfg)"
)
if (NOT UOS_ESP_OPENOCD OR NOT EXISTS "${UOS_ESP_OPENOCD}")
  message (
    WARNING
      "${PLATFORM_NAME}: no Espressif OpenOCD found (${UOS_ESP_OPENOCD}); "
      "the hwd tests cannot run. Install ESP-IDF's openocd-esp32 tool or set "
      "UOS_ESP_OPENOCD, and configure again."
  )
endif ()

# The images with a flash part (linker-wifi.ld: the Wi-Fi libraries' code;
# linker-flash.ld: the matrix test's input matrix): split after the build
# into <elf>.flash.bin (written at flash offset 0x400000, where the board
# maps 0x42400000) and <elf>.ram.elf (loaded into SRAM as usual).
set (UOS_ESP_WIFI_FLASH_OFFSET 0x400000)
set (UOS_ESP_FLASH_PART_APPS wifi-scan wifi-echo smp-mat-test)
# wifi-echo's PC side: scripts/wifi-host.py exchange, started by CTest beside
# the board's session (uos-hwd-host.py); it finds the board by its beacon.
find_package (Python3 COMPONENTS Interpreter REQUIRED)
foreach (_app IN LISTS UOS_TESTS_APPS)
  if (_app IN_LIST UOS_ESP_FLASH_PART_APPS AND TARGET "${_app}-hwd")
    set (_host "")
    if (_app STREQUAL "wifi-scan")
      set (_timeout 60) # scan, then the WPA2 join (up to 10 s)
    elseif (_app STREQUAL "wifi-echo")
      # scan, join, DHCP (~30 s), then the PC's exchange
      set (_timeout 240)
      set (_host HOST_COMMAND "${Python3_EXECUTABLE}" -I
           "${UOS_PLATFORM_DIR}/scripts/wifi-host.py" exchange --timeout 150)
    else ()
      set (_timeout 300)
    endif ()
    # A target of its own (a POST_BUILD step must live where the image's
    # target is created), built with `all`.
    add_custom_target (
      "${_app}-hwd-split" ALL
      COMMAND "${CMAKE_OBJCOPY}" -O binary -j .flash.text -j .flash.rodata
              "$<TARGET_FILE:${_app}-hwd>" "$<TARGET_FILE:${_app}-hwd>.flash.bin"
      COMMAND "${CMAKE_OBJCOPY}" -R .flash.text -R .flash.rodata
              "$<TARGET_FILE:${_app}-hwd>" "$<TARGET_FILE:${_app}-hwd>.ram.elf"
      DEPENDS "${_app}-hwd"
      VERBATIM)
    uos_tests_add_openocd (
      NAME "${PLATFORM_NAME}-${_app}-hwd"
      APP "${_app}"
      ELF "$<TARGET_FILE:${_app}-hwd>"
      CFG "${UOS_PLATFORM_DIR}/openocd.cfg"
      OPENOCD "${UOS_ESP_OPENOCD}"
      SCRIPTS "${UOS_ESP_OPENOCD_SCRIPTS}"
      COMMANDS
        "init"
        "reset halt"
        "program_esp @ELF@.flash.bin ${UOS_ESP_WIFI_FLASH_OFFSET} verify"
        "reset halt"
        "load_image @ELF@.ram.elf"
        "arm semihosting enable"
        "resume 0x40800000"
      ${_host}
      TIMEOUT ${_timeout})
    continue ()
  endif ()
  uos_tests_add_openocd (
    NAME
    "${PLATFORM_NAME}-${_app}-hwd"
    APP
    "${_app}"
    ELF
    "$<TARGET_FILE:${_app}-hwd>"
    CFG
    "${UOS_PLATFORM_DIR}/openocd.cfg"
    OPENOCD
    "${UOS_ESP_OPENOCD}"
    SCRIPTS
    "${UOS_ESP_OPENOCD_SCRIPTS}"
    COMMANDS
    "init"
    "reset halt"
    "load_image @ELF@"
    "arm semihosting enable"
    "resume 0x40800000"
    TIMEOUT
    300
  )
endforeach ()

message (STATUS "RISC-V esp32c6-weact: hwd tests registered (${PLATFORM_NAME})")

# The instrumentation suite's main(argc, argv) leaves both unused; with the
# board's -Werror that stops the build. Turned off for it only.
if (TARGET instrumentation-hwd)
  target_compile_options (instrumentation-hwd PRIVATE -Wno-unused-parameter)
endif ()
