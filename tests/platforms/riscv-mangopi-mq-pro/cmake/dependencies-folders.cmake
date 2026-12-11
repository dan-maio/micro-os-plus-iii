# -----------------------------------------------------------------------------
# Folders to add_subdirectory() for this platform.
# -----------------------------------------------------------------------------

message (
  VERBOSE
  "Including tests/platforms/${PLATFORM_NAME}/cmake/dependencies-folders.cmake..."
)

set (
  xpack_dependencies_folders
  # The portable harness suites. Their sources become test::<suite>, which the
  # tests' builder (board-tests/) builds for UOS_TESTS_SUITES.
  # The RISC-V port (xpm run link-deps).
  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-riscv"
  # The SD card's storage layer (sd::SdCard, the posix-io block device), for
  # the portable storage tests (xpm run link-deps).
  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-devices-storage"
  # The SOURCE_DIR is the `tests` folder.
  "${CMAKE_SOURCE_DIR}/xpacks/@xpack-3rd-party/arm-cmsis-rtos-validator"
  "${CMAKE_SOURCE_DIR}/xpacks/@xpack-3rd-party/chan-fatfs"
)

# The SMP test project's additions (cmake/uos-project.cmake).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-project.cmake")
