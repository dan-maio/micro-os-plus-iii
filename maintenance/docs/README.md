# µOS++ IIIe SMP — documentation

The documents of the SMP fork of µOS++ IIIe, by role. Each SMP document has a
PDF next to it, generated from the Markdown.

## The SMP kernel and its ports

| Document | Read it to… |
| --- | --- |
| [`smp-how-it-works.md`](smp-how-it-works.md) | understand how the kernel runs on several cores: the per-CPU state, the kernel lock, the scheduler, the context switch, the secondary cores' start-up; start here |
| [`building-aarch32-aarch64.md`](building-aarch32-aarch64.md) | build and run the AArch32 and AArch64 ports (Raspberry Pi Zero 2 W, 3 B, 4 B; Luckfox Lyra B) |
| [`cortexm-port.md`](cortexm-port.md) | understand the Cortex-M port: its four cores, its seven boards, where the SMP lives |
| [`posix-arch-port.md`](posix-arch-port.md) | understand the POSIX port, which runs the SMP kernel on the development machine |

The RISC-V port documents itself in its own repository
(`micro-os-plus-iii-riscv`, `README.md` and `docs/`).

## The tests

[`tests/`](tests/README.md) — how to run the tests, how the test framework
works, what each test does, and the complete list of tests with their folders,
boot code and probes.

## Upstream's notes

These files are upstream µOS++'s design notes, kept as upstream wrote them.
Upstream has since moved them to `maintenance/docs/`; the fork has not adopted
that layout yet.

| Document | Content |
| --- | --- |
| [`HISTORY.md`](HISTORY.md) | how CMSIS++ (now µOS++) was derived from the Keil CMSIS RTOS API |
| [`NOTES.md`](NOTES.md) | criticism of the CMSIS RTOS API, with the µOS++ answers |
| [`posix-io-howto.md`](posix-io-howto.md), [`posix-io-tty.md`](posix-io-tty.md) | the POSIX I/O layer and its TTY support |
| [`other-posix-systems.md`](other-posix-systems.md) | other RTOSes with POSIX compatibility |
| [`TODO.md`](TODO.md) | upstream's to-do list (upstream's current copy has a further section, on the Cortex-M code in the portable core) |

## Records

- [`history/`](history/) — documents that describe an earlier state: the test
  layout before the 2026-11 alignment with upstream, the migration diary
  (`STATUS.md`), and the comparisons and command references that were
  replaced.
- [`smp-integration/`](smp-integration/) — the integration with upstream:
  plans, reviews, the pull-request material.
- [`specs/`](specs/) — design specifications.

## Rules for these documents

The PDFs are made with `docs/scripts/md2pdf.sh <file.md>...` (pandoc and
WeasyPrint; `doc.css`, and `doc-landscape.css` for `TEST-List.md`).

The rules of [`tests/README.md`](tests/README.md) apply here too: the files
win over any document, one fact is written in one place, results carry a date,
and a superseded document moves to `history/` with a "History" note instead of
being edited into a second truth.

On 2026-11-30: `upstream-CHANGELOG.md` was removed (it was identical to the
repository's `CHANGELOG.md`); `STATUS.md`, `diff-smp2-vs-smp-riscv.md` and
`upstream-package.json` (upstream's 7.1.0 manifest, kept for comparison) were
moved to `history/`.
