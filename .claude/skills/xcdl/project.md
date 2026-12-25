# xcdl — µOS++ IIIe Rules

The rules of the `xcdl` skill that are specific to this project. They
extend `SKILL.md`, and take precedence where they differ.

## What is exported

- Only `xcdl-package.jsonc` exists (one component, `micro-os-plus.iii.rtos`);
  there is no `xcdl-test.jsonc`, since the test applications are in the
  tests package, and the tests project skips xCDL (`skipXcdl` in
  `tests/config/tests-templates.json`).
- `npm run xcdl-export` generates the top-level `CMakeLists.txt` (the
  `micro-os-plus-iii-rtos-interface` INTERFACE library, alias
  `micro-os-plus::iii-rtos`) and `meson.build`; after changing
  `xcdl-package.jsonc`, run it, and commit the generated files with
  the change.
- The component has `publicIncludeFolders` (`include` and
  `include/cmsis-plus/legacy`) and `sourceFiles`; it has no
  `dependencies`, no defines, and no compiler options, since the
  application and the platform supply them.

## `sourceFiles` and `sourceFiles2`

- Every file in `src/` that must be built is listed in `sourceFiles`,
  including the headers that live beside the sources (for example
  `src/libc/stdlib/atexit.h`); a new, renamed, or removed file is
  changed there, never in the generated files.
- `sourceFiles2` is not a property that the exporter reads: it lists the
  work-in-progress driver files (`src/driver/usart-wrapper.cpp` and
  similar) that are deliberately not built. Do not move a file from it
  to `sourceFiles` without the user asking, and do not report the
  difference as an omission.

## Configuration macros

The configuration macros are not listed in `xcdl-package.jsonc`; the
application defines them in its `<cmsis-plus/os-app-config.h>`, and
they are documented in `doxygen/pages/os-app-config.h` (see the
`os-app-config.h` files of the tests, in the tests package).
