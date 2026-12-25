# Project Facts for the Skills — µOS++ IIIe

This file is owned by the project; it was created once from the
template `npm-packages-helper/templates/first-time/.github/skills/project-liquid.md`, and it is never regenerated.

The skills in `.github/skills/` read the facts of the project from
`.github/skills/project-defaults.md` (generated, with the defaults for
the organisation and the project) and from this file. Add below, under
the same heading, only what differs from the default: the text of a
heading extends the default, or overrides it where the two disagree (a
heading that says "None", or "Not applicable", removes the default). A
heading that is absent keeps the default. The headings are: Tests,
Probes, Generated Files, Files Not to Commit, Review
Documents, Breaking Changes, Documentation Updates, and Paths
(see `.github/skills/README.md`).

A skill folder may also have its own `project.md`, for the rules of that
skill only; it takes precedence over this file.

`CLAUDE.md` describes the project (the port contract, the build, the
coding conventions, and the portability rule); read it first. The
headings below give only what the skills need from it, and what
differs from the defaults.

## Architecture Ports

This repository holds only the portable core. It never builds alone:
every application, and every test configuration, also links exactly
one architecture port, from a separate repository. In the µOS++ IIIe
Suite the ports are submodules, siblings of `rtos/`:

- `../targets/architectures/cortexm` (`micro-os-plus::iii-architecture-cortexm`),
  used by the QEMU and the board platforms;
- `../targets/architectures/synthetic-posix`
  (`micro-os-plus::iii-architecture-synthetic-posix`), used by the `synthetic-posix`
  platform;
- `aarch32`, `aarch64`, and `riscv` are placeholders (only a README);
  they are not ports to check.

A change to `namespace port`, to the `rtos/port/*.h` includes, or to
the semantics of the scheduler, thread, or clock internals must be
checked against both ports, and the ports changed with it when needed
(as separate commits, one in each repository). A review that touches
these areas reads the port sources: the versions that the test build
actually uses are under `tests/build/<config>/xpacks/@micro-os-plus/`,
and may be links to the folders of the suite or packages from the xPacks
store; say which. Check `git submodule status` and the branches of the
submodules first.

The tests package (`@micro-os-plus/micro-os-plus-iii-tests-sources`), the
devices, and the third-party packages are separate submodules too; a
finding about them goes to their repositories.

## Tests

This overrides the default: `xpm run test -C tests` runs the native
tests with the system compiler (`test-synthetic-posix-cmake-sys`), and the
default QEMU platform is the Cortex-M33.

- After minor changes, run the native tests with clang:

  ```sh
  xpm run test-synthetic-posix-cmake-clang -C tests
  ```

- After major changes (the scheduler, the synchronisation objects, the
  clocks, the startup, the C API, or the port contract), run
  `xpm run test-selected -C tests`, which runs the native tests with
  clang and the QEMU Cortex-M0 (Armv6-M Baseline), Cortex-M7F
  (Armv7E-M Mainline), Cortex-M33 (Armv8-M Mainline), and Cortex-M55
  (Armv8.1-M Mainline, with MVE) tests.

- For wide changes, `test-latest` runs the
  tests on all platforms.

  ```sh
  xpm run test-latest -C tests
  ```

- A change limited to the Cortex-M port, or to code compiled only for
  Cortex-M, needs only the QEMU tests; a change limited to the POSIX
  port needs only the native tests.
- Each `test-<platform>-cmake[-<toolchain>]` action prepares, builds,
  and runs both the debug and the release configurations. A
  configuration that was never installed needs
  `xpm install --config <name> -C tests` first (or the matching
  `install-*` action).
- The physical boards (`test-nucleo-f411re-cmake-gcc`,
  `test-nucleo-f767zi-cmake-gcc`, `test-nucleo-h745zi-cm7-cmake-gcc`,
  `test-nucleo-h745zi-cm4-cmake-gcc`,
  `test-nucleo-h533re-cmake-gcc`,
  `test-nucleo-f411re-cubemx-cmake-gcc`,
  `test-nucleo-f411re-cubemx-startup-cmake-gcc`,
  `test-nucleo-f767zi-cubemx-cmake-gcc`,
  `test-nucleo-f767zi-cubemx-startup-cmake-gcc`,
  `test-nucleo-h533re-cubemx-cmake-gcc`,
  `test-nucleo-h533re-cubemx-startup-cmake-gcc`,
  `test-nucleo-h745zi-cm7-cubemx-cmake-gcc`,
  `test-nucleo-h745zi-cm7-cubemx-startup-cmake-gcc`,
  `test-nucleo-h745zi-cm4-cubemx-cmake-gcc`,
  `test-nucleo-h745zi-cm4-cubemx-startup-cmake-gcc`,
  `test-raspberry-pi-pico-cmake-gcc`,
  `test-raspberry-pi-pico-sdk-cmake-gcc`,
  `test-raspberry-pi-pico-2-arm-cmake-gcc`,
  `test-raspberry-pi-pico-2-arm-sdk-cmake-gcc`) are
  run only after the user confirms that the board is connected and
  powered.
- When the ports, the devices, and the tests package are linked to the
  writable folders of the suite, run
  `xpm run link-dependencies -C tests` (or
  `xpm run link-dependencies --config <name> -C tests`; see "Working
  with local (writable) packages" in `CLAUDE.md`). When a test fails in
  CMake before compiling, check the links and the branches of the
  linked submodules first.
- The runs take minutes; run them in the background when they may
  exceed the tool timeout.
- The functional tests of a fix or a new behaviour go into the µTest++
  program of the API (`unit-cpp-api`, `unit-c-api`, `unit-posix-io`, or
  `unit-posix-layer`), which is in the tests package, not in this
  repository (in the suite, `tests/sources/sources/unit-*/src/`);
  `rtos-apis` only checks that the API calls are present and compile.
  A change to the tests package is a commit in its own repository, to
  be listed with the commit of this one.

## Probes

This overrides the default: the sources cannot be compiled alone,
since they need a port, the application configuration
(`<cmsis-plus/os-app-config.h>`), and the platform files. A probe is
compiled with the flags of the `unit-cpp-api` test of an existing test
build folder, linked with the objects of `unit-cpp-api-test` (except
those of the test itself), and run, natively or on QEMU:

```sh
node .github/skills/review-and-fix/scripts/build-probe.mjs \
  tests/build/synthetic-posix-cmake-clang-debug <scratch>/probe/p1.cpp
```

- The probe defines `int os_main (int argc, char* argv[])`, and reports
  with `trace::printf()`; its exit status is that of `os_main()`.
- Build the test folder first
  (`xpm run build --config <name> -C tests`). Use
  `synthetic-posix-cmake-clang-debug` (or `synthetic-posix-cmake-gcc-debug`)
  natively, `qemu-cortex-m7f-cmake-gcc-debug` for Armv7E-M,
  `qemu-cortex-m33-cmake-gcc-debug` for Armv8-M Mainline,
  `qemu-cortex-m55-cmake-gcc-debug` for Armv8.1-M with MVE, and
  `qemu-cortex-m0-cmake-gcc-debug` for Armv6-M; the QEMU probes run
  exactly as `ctest` runs `unit-cpp-api-test`.
- `--no-run` only compiles and links; extra compiler flags for the
  probe follow `--` (for example `-- -fno-exceptions -DP_CASE_2`). The
  flags apply to the probe only; the library objects are those of the
  test build, so a probe cannot change a configuration macro of the
  library (that needs a test configuration, or a temporary change to
  the `unit-cpp-api` `os-app-config.h`, reverted afterwards).
- On macOS, `synthetic-posix-cmake-gcc` uses `/usr/bin/g++`, which is
  Apple clang; GCC itself is tested by the `synthetic-posix-cmake-gcc<N>`
  configurations (or on the Linux test host).
- The synthetic POSIX port is non-preemptive (cooperative, on `libucontext`);
  a race that depends on preemption by the tick must be probed on
  QEMU.

## Generated Files

This overrides the default:

- The top-level `CMakeLists.txt` (the `micro-os-plus-iii-rtos-interface`
  INTERFACE library) and `meson.build` are generated from
  `xcdl-package.jsonc` with `npm run xcdl-export`, as in the default;
  they are never edited by hand, and every new source file is added to
  `xcdl-package.jsonc` (see the `xcdl` skill).
- `tests/` is generated in part, by
  `xpm run generate-tests-commons -C tests`, from the templates of the
  `build-helper` package, with the properties in
  `tests/config/tests-templates.json`: the files with a
  `DO NOT EDIT!` header (`tests/CMakeLists.txt`, `tests/cmake/`, the
  toolchain files, `tests/scripts/`, and all the platform files,
  except `cmake/definitions.cmake`, `cmake/artefacts.cmake`, and the
  `.jdebug` files of `nucleo-f411re`) are never edited; a change goes
  into the template, or into `tests-templates.json`. The test
  applications are not in this repository (they are in the tests
  package), and have no Meson or xCDL files here
  (`skipMeson` and `skipXcdl` are set).
- The top-level common files (the skills, `.gitignore`, `.npmignore`,
  `.github/workflows/`, `.vscode/settings.json`,
  `.settings/settings.json`, `maintenance/config/.prettierignore`, and
  the scripts in `maintenance/scripts/`) come from the
  `npm-packages-helper` templates, as in the default.
- The reference pages are generated by Doxygen from `doxygen/` into the
  website source repository (outside this one); nothing generated by
  Doxygen is committed here.

## Files Not to Commit

- The `micro-os-plus-micro-os-plus-iii-*.tgz` packages left by
  `npm pack`, the `tests/build/` folders, and `.DS_Store`.
- The files that the user is editing at the same time (often
  `tests/package.json`); never include them in a commit or a stash
  unless the user says so.

## Review Documents

- `maintenance/docs/CODE-REVIEW-1.md` was written before the review
  skills existed, by the `review-and-fix` workflow, in an earlier
  format, which is kept:
  - a summary table, with one row per finding (number, severity, file,
    and title), the title followed by `(**fixed**)` once fixed;
  - one `## #N - <title>` section per finding, with a `**Status:**`
    line: `open`, then `fixed in <short hash> (issue #<n>), with ...`,
    or `decided: <what>`;
  - the sections `Analysis before fixing`, `Fix applied`, and
    `Verification`, added to a finding while it is fixed.

  Mark its items in that format. It counts as an earlier code review,
  so the next one is `CODE-REVIEW-2.md`, in the format of
  `.github/skills/review-common.md`.

- `maintenance/docs/TODO.md` and `maintenance/docs/NOTES.md` are
  maintainer notes, not review reports.

## Breaking Changes

In addition to the default:

- the C API (`os-c-api.h`) and the sizes and the layout of the opaque
  storage structures in `os-c-decls.h`, which must match the C++
  objects;
- the legacy CMSIS RTOS API (`include/cmsis-plus/legacy/cmsis_os.h`);
- the configuration macros (`OS_INTEGER_*`, `OS_INCLUDE_*`, `OS_USE_*`,
  `OS_BOOL_*`, `OS_DISABLE_*`), their names and their defaults, and the
  headers that the application supplies (`os-app-config.h`,
  `platform.h`);
- the port contract (the `os::rtos::port` declarations and the
  `rtos/port/*.h` files that the ports provide); a change there
  requires matching releases of the ports;
- the observable behaviour of the RTOS: which functions may be called
  from interrupt handlers, the `result_t` codes returned, the wake-up
  order, the priority inheritance, and the timer defaults. A behaviour
  change that is not breaking in the API is still listed in
  `CHANGELOG.md` as `**Behaviour change:** ...`.

## Documentation Updates

This overrides the default ("The project has no website"):

- The reference pages (<https://micro-os-plus.github.io/reference/>)
  are generated by Doxygen from the comments in `include/` and `src/`
  and from the pages in `doxygen/pages/`, with the configuration in
  `doxygen/`; they are regenerated by the maintainer at release time.
  Update the comments with every change, as the `doxygen-review` skill
  requires.
- The user manual (<https://micro-os-plus.github.io/user-manual/>)
  lives in the website repository; when a change contradicts it, tell
  the user, and do not edit it from here.
- Update by hand: `CHANGELOG.md` (a dated entry for each user-visible
  change; `**Behaviour change:** ...` for the changes of behaviour),
  `README.md` (the tested compilers and platforms), the READMEs in
  `tests/` and its sub-folders, `CLAUDE.md`, and, at release time,
  `include/cmsis-plus/os-versions.h` and
  `maintenance/docs/README-MAINTAINER.md`.

## Paths

- The paths are relative to the repository root. In the reports, the
  paths under the public include folder may be shortened to the form
  used by `#include` (for example `cmsis-plus/rtos/os-thread.h` for
  `include/cmsis-plus/rtos/os-thread.h`), once the report says so;
  `src/` paths are always written in full. The port files are named
  with the port repository
  (`micro-os-plus-iii-architecture-cortexm: src/rtos/os-core.cpp`).
