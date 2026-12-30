# The µOS++ IIIe SMP tests — documentation

The tests of the SMP fork live in the kernel's `tests/` folder and are driven
by xpm, CMake and CTest (QEMU, the host, and the boards through OpenOCD or
`xfel`). This folder holds one document per role:

| Document | Role | Read it to… |
| --- | --- | --- |
| [`RUNNING-TESTS.md`](RUNNING-TESTS.md) | how to run | install, build and run all the tests, one architecture, one board or one case; probes, boards, PC-side tools |
| [`TESTS-DEVELOPER-GUIDE.md`](TESTS-DEVELOPER-GUIDE.md) | how it works | understand the four layers (`package.json`, the CMake tree, the board-tests builder, CTest), write a test, add a configuration or a board |
| [`TESTS-CATALOG.md`](TESTS-CATALOG.md) | what each test does | read what a test checks, which platforms run it, and the last recorded results |
| [`TEST-List.md`](TEST-List.md) | the complete matrix | find, for every test, its folders, boot code, linker script, libraries and devices, probe and command |

Board guides, for running one test by hand or for one board's details:

| Document | Board |
| --- | --- |
| [`RPI4B-TESTS-HOWTO.md`](RPI4B-TESTS-HOWTO.md) | Raspberry Pi 4 B: build, run, the Ethernet tests, clean |
| [`RPI4B-HARDWARE-STEPS.md`](RPI4B-HARDWARE-STEPS.md) | Raspberry Pi 4 B: one test through OpenOCD, step by step |
| [`RPI-ZERO-2W-HARDWARE-STEPS.md`](RPI-ZERO-2W-HARDWARE-STEPS.md) | Raspberry Pi Zero 2 W: one test through OpenOCD, step by step (AArch32 and AArch64) |

Each document has a PDF next to it, generated from the Markdown.

## Rules for these documents

- **Keep `TEST-List.md` in sync with the catalogue.** Its "What it does" lines
  come from `TESTS-CATALOG.md`: after a change to the catalogue, run
  `maintenance/maintenance/docs/scripts/update-test-list-descriptions.py` (it rewrites only those
  lines; `--check` reports without writing), then
  `maintenance/maintenance/docs/scripts/md2pdf.sh maintenance/docs/tests/TEST-List.md`. A new test needs its row
  in the catalogue first; the script reports a test without one.
- **The files win.** Every statement is checked against the files it names
  (`tests/package.json`, the CMake files, the platform folders); when a
  document disagrees with them, the document is wrong.
- **One role, one document.** A fact is written once, in the document of its
  role, and the others link to it.
- **Results carry a date** and say where they were obtained; a result that was
  not re-run is not presented as current.
- **Superseded documents move to [`../history/`](../history/)** with a
  "History" note at the top, instead of being edited into a second truth.

## History

On 2026-11-30 this folder was reorganised:

- `README.md`, `README-DEVELOPER.md` and `README-MAINTAINER.md` were removed:
  they were older copies of the package's own files in the repository root,
  with clone commands for a repository name this project does not use.
- `COMMANDS.md` was merged into `RUNNING-TESTS.md` and moved to
  [`../history/COMMANDS.md`](../history/COMMANDS.md).
- `test-framework.md` (an analysis of upstream's framework at an old commit)
  and `TESTS-XPACK-SYSTEM.md` (upstream's framework mixed with the fork's, 22
  platforms instead of 32, no RISC-V) were moved to
  [`../history/`](../history/); `TESTS-DEVELOPER-GUIDE.md` is the framework
  guide.
- `TEST-List.md` was added.

The test layout and scripts before the 2026-11 alignment with upstream are
also in [`../history/`](../history/).
