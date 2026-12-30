  xpack_dependencies_folders
  # Project dependencies. The BINARY_DIR is the `build/<config>` folder.
  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-architecture-cortexm"
  # The SOURCE_DIR is the `tests` folder.
  "${CMAKE_SOURCE_DIR}/xpacks/@xpack-3rd-party/arm-cmsis-rtos-validator"
  "${CMAKE_SOURCE_DIR}/xpacks/@xpack-3rd-party/chan-fatfs"
  # Build configuration dependencies. None.
# The SMP test project's additions (cmake/uos-project.cmake).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-project.cmake")
