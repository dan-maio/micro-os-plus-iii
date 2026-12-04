# platforms/synthetic-posix

Support files for building application to run as native processes
on GNU/Linux and macOS.

In the SMP fork, the tests pass on GNU/Linux. On macOS they build (every test
uses libucontext there, and the SD-card and network tests are not registered),
but the SMP tests fail: the secondary CPUs never receive their tick or IPI
signals. See the suite's `MACOS-NATIVE-TESTS.md`.

The platform specific include header is currently empty:

- `include/cmsis-plus/platform.h`

## RPATH

To accommodate for the custom library path, ask the compiler
for the actual path and use `-Wl,-rpath` during link.

For older GCC (like 11) it is still necessary to use -static-* on macOS.
