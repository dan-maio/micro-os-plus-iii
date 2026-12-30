# -----------------------------------------------------------------------------
# Folders to add_subdirectory() for this platform.
#
# The Cortex-M port (and, through it, the kernel and the devices package) is
# added by tests-main.cmake. Only the portable suites are listed here.
# -----------------------------------------------------------------------------

message (
  VERBOSE
  "Including tests/platforms/${PLATFORM_NAME}/cmake/dependencies-folders.cmake..."
)

set (
  xpack_dependencies_folders
  # The one harness suite this board runs; its sources become test::fp-switch,
  # which the port's board_test_libs() names for platforms/cortexm-pico2-rp2350b-psram/tests/
  # fp-switch/.
  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-architecture-cortexm"
  # The device packages this board's chip needs (xpm link, as the port).
  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-devices-rp2xxx"
  "${CMAKE_BINARY_DIR}/xpacks/@xpack-3rd-party/arm-cmsis-core"
  "${CMAKE_SOURCE_DIR}/device-qemu-cortexm"
)

# The SMP test project's additions (cmake/uos-project.cmake).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-project.cmake")
