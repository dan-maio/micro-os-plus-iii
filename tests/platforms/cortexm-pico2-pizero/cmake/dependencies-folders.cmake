# -----------------------------------------------------------------------------
# Folders to add_subdirectory() for this platform.
#
# The Cortex-M port (and, through it, the kernel and the devices package) is
# added by tests-main.cmake. This platform is hardware-only, so there is no
# generic QEMU device to add either.
# -----------------------------------------------------------------------------

message (
  VERBOSE
  "Including tests/platforms/${PLATFORM_NAME}/cmake/dependencies-folders.cmake..."
)

set (xpack_dependencies_folders  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-architecture-cortexm"
  # The device packages this board's chip needs (xpm link, as the port).
  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-devices-rp2xxx")

# The SMP test project's additions (cmake/uos-project.cmake).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-project.cmake")
