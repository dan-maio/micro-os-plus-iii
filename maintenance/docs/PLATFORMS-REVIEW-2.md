# Consistency check of the test platforms

Date: 2026-12-10 23:43, on branch `xpack-development`, commit
`005807ec`, with the uncommitted changes of the working tree; the
platform templates in `helpers/tests` (`master`, `f585ab5`, with
uncommitted changes).

Scope: `tests/platforms/` (all 25 platforms), their templates in
`helpers/tests/templates/common/_micro-os-plus-iii/tests/platforms/`,
`tests/config/tests-templates.json`, the platform lists of
`tests/package.json`, and the statements about the platforms in
`tests/README.md`, `.claude/project.md`, and `.claude/skills/project.md`.
The build folders were read only to confirm the compiler options
(`compile_commands.json`). Excluded: the device packages, and the
µTest++ platforms.

Earlier report: `PLATFORMS-REVIEW-1.md`; of its 19 problems, 18 were
fixed meanwhile, and 1 (#3, deferred) is carried over.

Summary: 15 problems: 3 functional (1 carried over), 10 documentation,
2 names.

## Note on generated files

Every file in `tests/platforms/` is either generated from a liquid
template (with a `DO NOT EDIT` header) or an identical copy of a file
in the `helpers/tests` templates
(`templates/common/_micro-os-plus-iii/tests/platforms/<platform>/...`);
the only exceptions are the hand-written `cmake/definitions.cmake` and
`cmake/artefacts.cmake` files, and the two `.jdebug` files of
`nucleo-f411re` (#2). The fixes of #4 to #9, #14, and #15 are therefore
made in the templates, and the platforms are regenerated with
`npm run generate-tests-commons` in `tests`. Below, `<T>` stands for
`helpers/tests/templates/common/_micro-os-plus-iii/tests/platforms`.

## 1. Functional consistency

- **#1 — The `-Wno-*` options of the device libraries reach the
  RTOS.** (PLATFORMS-REVIEW-1.md #3) Still present: in
  `build/nucleo-f411re-cubemx-cmake-gcc-debug/compile_commands.json`,
  `src/rtos/os-thread.cpp` is compiled with `-Wno-cast-align`,
  `-Wno-conversion`, `-Wno-duplicated-branches`, `-Wno-padded`,
  `-Wno-psabi`, `-Wno-redundant-decls`, `-Wno-switch-default`,
  `-Wno-switch-enum`, and `-Wno-unused-parameter`, which come from the
  `INTERFACE` options of the `stm32cubemx-*` libraries. Deferred by
  decision (the `-cubemx*` platforms keep the interface libraries).
- **#2 — The Ozone projects point to a removed build folder.** (withdrawn: the files are kept as they are, by decision)
  `nucleo-f411re/instrumentation.jdebug:36` and
  `nucleo-f411re/rtos-api-test-instrumentation.jdebug:35` open
  `../../build/nucleo-f411re-cmake-debug/platform-bin/*.elf`; the build
  folders are now named `nucleo-f411re-cmake-gcc-debug`, and have no
  `platform-bin` folder. The commented lines 29-30 and 35 still refer to
  the old repository (`micro-os-plus-iii/micro-os-plus-iii.git`). These
  are the only platform files without a template, and no other platform
  has `.jdebug` files. Either update them (and decide whether they
  belong in the templates), or remove them.
- **#3 — `boards`, `boardConfigurations`, and `tests` are not used.** (fixed: `tests` is used; the other two lists are kept for a planned use, in step with `configs-boards`, and the `helpers/tests` README says so)
  `tests/config/tests-templates.json:28-66` defines the three lists, and
  the `helpers/tests` `README.md:84-88` says that they select the boards,
  but `maintenance/scripts/generate-tests-commons.mjs` reads only
  `platforms`, `skipMeson`, and `skipXcdl`, and no `_micro-os-plus-iii`
  template refers to `testsConfig` (only the IVe `first-time` templates
  do). The lists are already out of step with the `configs-boards`
  property of `tests/package.json:95-115` (the order of the H745 cores
  differs). Question: are they kept for a planned use, or should they be
  removed (and the `helpers/tests` README corrected)?

## 2. Documentation

### `nucleo-f411re-cubemx`, `nucleo-f411re-cubemx-startup`

- **#4 — False comment on the libraries.** (fixed)
  `cmake/dependencies-libraries.cmake:30-31` says "No HAL/CubeMX driver
  objects any more; the clock and the LED are brought up directly on the
  CMSIS registers", but `device-stm32f411re/CMakeLists.txt:54-57` links
  `micro-os-plus::stm32cubemx-application` and
  `micro-os-plus::stm32cubemx-drivers`, and the clock and the LED are
  brought up by the CubeMX code and the BSP. The list of the common
  libraries in lines 27-28 also differs from the siblings ("common-options,
  diag-trace, platform and semihosting" against "common-options and
  platform"). Use the text of `nucleo-f767zi-cubemx`. Templates:
  `<T>/nucleo-f411re-cubemx/cmake/dependencies-libraries-liquid.cmake`
  and `<T>/nucleo-f411re-cubemx-startup/cmake/dependencies-libraries-liquid.cmake`.

### `nucleo-h533re-cubemx`, `nucleo-h533re-cubemx-startup`

- **#5 — The comments say that the HAL is not used.** (fixed)
  `cmake/dependencies-folders.cmake:41-43` ("the HAL and the
  CubeMX-generated code are not built") and
  `device-stm32h533re/CMakeLists.txt:59-61` (`-cubemx`) and `:75-77`
  (`-cubemx-startup`) ("its HAL and its CubeMX-generated code are not
  used") were copied from the base `nucleo-h533re`; the next lines link
  `micro-os-plus::stm32cubemx-application` and
  `micro-os-plus::stm32cubemx-drivers`. Templates: the
  `cmake/dependencies-folders-liquid.cmake` and
  `device-stm32h533re/CMakeLists.txt` files of both platforms in `<T>`.
- **#6 — IVe hook name in the LED driver.** (fixed) `src/led-green.cpp:35` says
  that `cubemx_main()` is called from
  `micro_os_plus_startup_initialise_hardware_hook()`, the IVe name; in
  IIIe it is called from `os_startup_initialize_hardware()`
  (`src/hooks.cpp:45`). Templates: `<T>/nucleo-h533re-cubemx/src/led-green.cpp`
  and `<T>/nucleo-h533re-cubemx-startup/src/led-green.cpp`.

### `nucleo-f411re`, `nucleo-f767zi`

- **#7 — `system-clock.h` names the H533 source file.** (fixed)
  `device-stm32f411re/include/stm32f411re/system-clock.h:71` and
  `device-stm32f767zi/include/stm32f767zi/system-clock.h:86` say
  "Defined in `src/system-stm32h533xx.cpp`"; the objects are defined in
  `src/system-stm32f411xe.cpp:38` and `src/system-stm32f767xx.cpp:38`.
  Templates: the same paths under `<T>/nucleo-f411re` and
  `<T>/nucleo-f767zi`.

### `nucleo-h745zi-cm7`, `nucleo-h745zi-cm4`

- **#8 — Wrong reference in the LED driver.** (fixed) `src/led-green.cpp:19-23`
  says that the `-Wold-style-cast` warnings are silenced
  "since micro-os-plus/device.h only covers casts made while parsing
  stm32h7xx.h"; the header is `cmsis_device.h` (`micro-os-plus/device.h`
  is the IVe name), and it does not silence `-Wold-style-cast` at all
  (it silences `-Wsign-conversion`, `-Wuseless-cast`, `-Wnested-externs`,
  and `-Wredundant-decls`). Templates:
  `<T>/nucleo-h745zi-cm7/src/led-green.cpp` and
  `<T>/nucleo-h745zi-cm4/src/led-green.cpp`.

### All the Nucleo platforms

- **#9 — Uneven Doxygen documentation between siblings.** (fixed) The same
  files are documented in some platforms and not in others (counts of
  `@brief`):
  - `include/<platform>/led-green.h`: none in `nucleo-f411re` and
    `nucleo-f767zi`, 10 in all the others;
  - `system-clock.h`: 8 in `nucleo-h533re`, 1 in `nucleo-f411re` and
    `nucleo-f767zi`, none in the four H745 copies;
  - `device-*/src/exception-handlers.cpp`: one in the three H533 and the
    base F411 and F767 platforms, none in the F411 and F767 `-cubemx*`
    and in all six H745 platforms;
  - `src/hooks.cpp`: documented in the base F411, F767, and H533, and in
    the four Pico platforms, not in the `-cubemx*` and H745 platforms;
  - `src/led-green.cpp`: documented only in the Pico platforms.

  The project rules require Doxygen comments on all the declarations
  and definitions. A `doxygen-review` of `<T>` would be the way to
  bring them in line.

- **#10 — "Project dependencies" against "Portable dependencies".** (fixed) The
  three F411 platforms label the first group of
  `cmake/dependencies-folders.cmake` "Project dependencies."; the other
  22 platforms use "Portable dependencies.". Templates: the
  `cmake/dependencies-folders-liquid.cmake` files of the three F411
  platforms in `<T>`.
- **#11 — Inconsistent copyright years.** (fixed) The platform files carry five
  forms: `2022-2026` (127 files), `2026` (98), `2023-2025` (58, in the
  F411, F767, and H745 families, many of them changed in 2026),
  `2023-2026` (40), and `2025` (2). Question: should the files changed
  in 2026 be brought to `-2026`, or are the years intentionally left as
  they are?

### `tests/README.md`

- **#12 — The list of platforms omits `qemu-cortex-m33`.** (fixed) Lines 19-61
  list 24 platforms; `qemu-cortex-m33`, which is the default platform,
  is missing.

### `.claude/project.md`

- **#13 — Stale description of the base F411 and F767 platforms.** (fixed)
  Lines 217-219 say that `nucleo-f411re` and `nucleo-f767zi` are built
  "with the STM32 device packages"; since PLATFORMS-REVIEW-1.md #1 they
  use only the CMSIS headers of the packages, as `nucleo-h533re` does
  (described in lines 231-234). The suite `.claude/project.md:41-43`
  has the same gap: the F411 and F767 rows do not say "only the CMSIS
  headers", and none of the three rows mentions the `-cubemx*`
  platforms, which use the HAL and the CubeMX code (fixed in the suite,
  not here).

## 3. Names

- **#14 — Stale include guard in `synthetic-posix`.** (fixed)
  `synthetic-posix/include/cmsis-plus/platform.h` uses
  `PLATFORM_NATIVE_PLATFORM_H_`, the name of the old `native` platform;
  all the other platforms use `PLATFORM_<PLATFORM>_PLATFORM_H_`.
  Expected: `PLATFORM_SYNTHETIC_POSIX_PLATFORM_H_`. Template:
  `<T>/synthetic-posix/include/cmsis-plus/platform.h`.
- **#15 — Three styles of include guards in `cmsis_device.h`.** (fixed) The F411,
  F767, and H745 copies use `MICRO_OS_PLUS_DEVICE_H_` (the guard of the
  IVe `micro-os-plus/device.h`), the H533 copies use `CMSIS_DEVICE_H_`,
  and the two Pico `-sdk` copies use
  `PLATFORM_<PLATFORM>_CMSIS_DEVICE_H_`. Expected: one style that
  matches the file name, for example `CMSIS_DEVICE_H_` in the
  `device-*` folders. Templates: the `cmsis_device.h` files of the 12
  F411, F767, and H745 platforms in `<T>`.

## 4. Verified as consistent

- The 25 platform folders, the `platforms` list of
  `tests/config/tests-templates.json`, the build configurations, and the
  `test-*` actions of `tests/package.json` (19 board actions, listed
  identically in `.claude/skills/project.md:87-104`) use the same names.
- Every file in `tests/platforms/` other than `definitions.cmake`,
  `artefacts.cmake`, and the two `.jdebug` files is either generated
  from a liquid template or identical to its template.
- The device `CMakeLists.txt` files are plain copies of their templates
  in all 15 Nucleo platforms (none carries a `DO NOT EDIT` header,
  consistently).
- The `platform.h` include guards of the other 24 platforms match their
  names.
- `cmake/dependencies-folders.cmake` of every platform has the
  "Platform specific dependencies." group.
- The `PICO_*` settings are in `cmake/definitions.cmake` of the `-sdk`
  platforms, and no longer in `dependencies-folders.cmake`.
- No other IVe identifiers (`micro_os_plus::`,
  `micro-os-plus/platform.h`, `micro-os-plus/architecture*`) remain in
  the platform sources, CMake files, linker scripts, or READMEs.
- The platform READMEs repeat no paragraph, and pass Prettier.
- The fixes of PLATFORMS-REVIEW-1.md #1, #2, and #4 to #19 are present.

## 5. Proposed next steps

- Fix the comments in the templates (#4 to #8, #10), and the include
  guards (#14, #15), then regenerate the platforms and rebuild the
  affected configurations; these changes do not alter the generated
  code, apart from the guards.
- Decide on #2 (update or remove the `.jdebug` files), #3 (keep or
  remove the unused lists), and #11 (the copyright years).
- Correct the hand-written documentation (#12, #13).
- Run a `doxygen-review` of the platform templates (#9).
- #1 stays deferred.
