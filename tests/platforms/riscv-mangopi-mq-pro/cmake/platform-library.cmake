# -----------------------------------------------------------------------------
# Platform library — µOS++ III RISC-V on the MangoPi MQ-Pro (Allwinner D1, T-Head C906, RV64GC).
#
# micro-os-plus::platform is the port plus the board and the kernel. The
# board's tests and the harness suites link the port and the board directly
# (through the tests' builder); this target is what a consumer of the whole
# platform would link.
# -----------------------------------------------------------------------------

message (
  VERBOSE
  "Including tests/platforms/${PLATFORM_NAME}/cmake/platform-library.cmake..."
)

# The board: its facts (cmake/board.cmake) and micro-os-plus::board.
include ("${CMAKE_CURRENT_LIST_DIR}/board.cmake")
include ("${CMAKE_SOURCE_DIR}/cmake/uos-riscv-board.cmake")
uos_riscv_board_library ()

add_library (platform-riscv-mangopi-mq-pro-interface INTERFACE EXCLUDE_FROM_ALL)

target_include_directories (
  platform-riscv-mangopi-mq-pro-interface INTERFACE "include"
)

target_compile_definitions (
  platform-riscv-mangopi-mq-pro-interface
  INTERFACE "${xpack_platform_compile_definition}" _GNU_SOURCE
)

target_link_libraries (
  platform-riscv-mangopi-mq-pro-interface
  INTERFACE
    micro-os-plus::riscv
    micro-os-plus::board
    micro-os-plus::iii-rtos
)

add_library (micro-os-plus::platform ALIAS platform-riscv-mangopi-mq-pro-interface)

# The microSD card as the storage package's `sd::SdCard` (SD_BACKEND_SMHC):
# the board's SDC0 driver (wifi/src/sd/, the one wifi-net uses), unchanged,
# behind sd/'s eight-method wrapper; with the package's posix-io block device,
# the card is /dev/sd for the portable storage tests (UOS_BOARD_SD_POSIX,
# board.cmake). No microSD card with the JTAG probe: it is on the card's pins.
add_library (platform-riscv-mangopi-mq-pro-sd-posix-interface INTERFACE EXCLUDE_FROM_ALL)
target_sources (
  platform-riscv-mangopi-mq-pro-sd-posix-interface
  INTERFACE "${CMAKE_CURRENT_LIST_DIR}/../sd/src/sd_smhc.cpp"
            "${CMAKE_CURRENT_LIST_DIR}/../wifi/src/sd/sd_card.cpp"
)
target_include_directories (
  platform-riscv-mangopi-mq-pro-sd-posix-interface
  INTERFACE "${CMAKE_CURRENT_LIST_DIR}/../sd/include"
            "${CMAKE_CURRENT_LIST_DIR}/../wifi/src"
)
target_compile_definitions (
  platform-riscv-mangopi-mq-pro-sd-posix-interface INTERFACE SD_BACKEND_SMHC
)
target_link_libraries (
  platform-riscv-mangopi-mq-pro-sd-posix-interface
  INTERFACE micro-os-plus::devices-storage-sd
            micro-os-plus::devices-storage-posix
)
add_library (micro-os-plus::mangopi-mq-pro-sd-posix ALIAS platform-riscv-mangopi-mq-pro-sd-posix-interface)
message (
  VERBOSE
  "> micro-os-plus::platform -> platform-riscv-mangopi-mq-pro-interface"
)
