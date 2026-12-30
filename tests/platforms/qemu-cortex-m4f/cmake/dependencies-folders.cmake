# -----------------------------------------------------------------------------
# Folders to add_subdirectory() for this platform.
#
# The Cortex-M port (and, through it, the kernel and devices) is added by
# tests-main.cmake. Here are the portable suites and the generic device.
# -----------------------------------------------------------------------------

set (
  xpack_dependencies_folders
  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-architecture-cortexm"
  # The generic QEMU Cortex-M device (vectors, CMSIS).
  "${CMAKE_SOURCE_DIR}/device-qemu-cortexm"
  # The SOURCE_DIR is the `tests` folder.
  "${CMAKE_SOURCE_DIR}/xpacks/@xpack-3rd-party/arm-cmsis-rtos-validator"
  "${CMAKE_SOURCE_DIR}/xpacks/@xpack-3rd-party/chan-fatfs"
  # The BINARY_DIR is the `build/<config>` folder.
  "${CMAKE_BINARY_DIR}/xpacks/@xpack-3rd-party/arm-cmsis-core"
)

# The SMP test project's additions (cmake/uos-project.cmake).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-project.cmake")
