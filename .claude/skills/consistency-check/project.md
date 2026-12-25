# Consistency Check — µOS++ IIIe Rules

The rules of the `consistency-check` skill that are specific to this
project. They extend `SKILL.md`, and take precedence where they differ.

## Scope

In addition to the exclusions of `SKILL.md`, do not check
`maintenance/inspiration/` (third-party reference code),
`maintenance/templates/` (templates and work-in-progress headers, not
compiled), `tests/deprecated/` (not built), and `doxygen/orig/`. The
files generated from the `build-helper` templates (with a `DO NOT EDIT!`
header, in `tests/`) are checked only against their template and
`tests/config/tests-templates.json`; the test applications and the
STM32CubeMX code are in other repositories (the tests package and the
device packages), and are not checked here.

## Build and Test Configurations

This replaces the per-platform action names of `SKILL.md`, which do not
match `tests/package.json`:

- The configurations are named
  `<platform>-cmake-<toolchain>-<debug|release>`, and each platform and
  toolchain has both a debug and a release configuration.
- Each platform and toolchain has one `test-<platform>-cmake[-<toolchain>]`
  action, which prepares, builds, and tests both configurations; the
  groups are `test-synthetic-posix-cmake-all` and
  `test-qemu-cortex-cmake-all`, and the boards have
  `install-`, `build-`, `test-`, and `clean-nucleo-*-cmake-gcc` actions.
  The actions and the configurations are generated from
  `tests/config/tests-templates.json`; check that the list of platforms
  there matches the folders of `tests/platforms/`.
- Installation and cleaning are composite actions, with one line per
  configuration: `install`, `install-ci`, `install-selected`,
  `install-latest`, `install-all`, `install-boards`, and the matching
  `clear-*` and `clean-*` actions; `link-dependencies` links the
  packages. Check that each list names every configuration it should,
  exactly once, and none that does not exist (`install-all` and
  `clean-all` cover all the configurations; `install-ci` matches
  `test-ci`, and `install-selected` matches `test-selected`), and that
  `link-dependencies` links every dependency that `tests/package.json`
  declares.
- `.github/workflows/test-ci.yml`, `test-pr.yml`, and `test-all.yml`
  call `install-ci`/`test-ci` and `install-all`/`test-all`; the
  platforms they run on match the `os.platform` conditions of these
  actions.
- Each folder in `tests/platforms/` has a `README.md`, a
  `CMakeLists.txt`, and `cmake/dependencies-folders.cmake`, which adds
  the right port (`micro-os-plus-iii-architecture-cortexm` or
  `micro-os-plus-iii-architecture-synthetic-posix`) from the configuration's `xpacks/`
  folder; the QEMU platforms use the devices of the
  `micro-os-plus-iii-devices-qemu-cortexm` package, and the boards the
  STM32 device packages, the Raspberry Pi device package, or the Pico
  SDK.
- The test applications are in the tests package, which `tests-templates.json`
  and the platform files name (`rtos-apis`, the `unit-*` tests, `mutex-stress`, and
  `cmsis-os-validator`); each exists in the package
  (`tests/xpacks/@micro-os-plus/micro-os-plus-iii-tests-sources/sources/`), and
  the READMEs name the platforms that build it.

## Build System Integration

This extends the `xcdl-package.jsonc` check of `SKILL.md`: the source
files in `sourceFiles` of `xcdl-package.jsonc` (and in the generated
`CMakeLists.txt` and `meson.build`) match the files in `src/` (a file
present but not listed is not built; the work-in-progress driver files
in `sourceFiles2` are deliberately not built), the generated files are
in step with `xcdl-package.jsonc` (run `npm run xcdl-export` and check
that nothing changes), and the folders in `publicIncludeFolders` exist.

## Documentation and Versions

- The version in `package.json`, `include/cmsis-plus/os-versions.h`,
  `README.md`, and the latest entry of `CHANGELOG.md` agree (a
  `-pre` version in `package.json` on `xpack-development` is expected).
- The tested compilers and platforms listed in `README.md` and
  `tests/README.md` match the configurations of `tests/package.json`.
- The `INPUT`, `EXCLUDE`, and `PREDEFINED` settings of
  `doxygen/config-common.doxyfile` name files and macros that exist.
- `CLAUDE.md` and the skills (`.github/skills/project.md` and the
  `project.md` files of the skill folders) describe the current
  actions, folders, and ports.
