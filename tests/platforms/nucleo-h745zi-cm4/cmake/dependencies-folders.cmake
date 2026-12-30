  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-architecture-synthetic-posix"
  # The SD card as a posix-io block device (the portable storage tests).
  "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-devices-storage"
  # Project dependencies. The BINARY_DIR is the `build/<config>` folder.
  "${CMAKE_BINARY_DIR}/xpacks/@xpack-3rd-party/libucontext"
  # The SOURCE_DIR is the `tests` folder.
  "${CMAKE_SOURCE_DIR}/xpacks/@xpack-3rd-party/arm-cmsis-rtos-validator"
  "${CMAKE_SOURCE_DIR}/xpacks/@xpack-3rd-party/chan-fatfs"
  # Build configuration dependencies. None
