# Rules for coding agents working on Glint

These rules apply to every change. If a rule and a request conflict, stop and ask the owner. Do not silently narrow a requirement, a test, a speed budget, or a warning.

## Language, platform, and license

- C++20. No compiler-specific extensions unless the owner agrees.
- Qt 6.12 when the GUI or QCanvasPainter is involved. Keep the core data model free of Qt until a later PR has a reason to change that.
- Linux first. Windows and macOS come later, after the owner decides.
- MIT license. Every new source file carries the project copyright and is covered by `LICENSE`.
- Developed independently. Never copy, port, translate, or closely adapt code from NanoVNA-Saver or nanovna-saver-cpp. Those projects are GPL. Looking at published behavior or the owner's notes is fine. Reading their source in order to reproduce it is not.
- Do not add a dependency without checking its license and recording it. Qt Canvas Painter is GPL-3.0 or a commercial Qt license, not LGPL. See DESIGN.md.

## Quality bar

- GCC and Clang, Release, with warnings as errors (`-Werror`). A warning is a failed build.
- Every feature lands with tests in the same PR. A bug fix lands with a test that would have failed before the fix.
- Speed budgets in DESIGN.md are requirements. Benchmarks guard them. If a budget is missed, fix the code or ask the owner to change the budget. Do not delete the benchmark, loosen the assertion, or mark the test skipped to make CI green.
- Do not weaken, skip, or delete a test to get a change merged. If a test is wrong, fix the test and explain why in the PR.
- Sanitizer builds (ASan and UBSan, leak detection on) must stay clean.

## How to land work

- Small PRs, one at a time. Follow the milestone order in DESIGN.md unless the owner reorders it.
- One PR does one job. Do not mix a refactor, a feature, and a drive-by cleanup.
- Do not start the next milestone while the previous PR is still open, unless the owner says to.
- This repository started as planning only. Do not write the plotting library until the owner has reviewed DESIGN.md and asked for implementation.

## Julia

- In Julia code (examples and bindings), a function that returns a value uses an explicit `return`.

## Writing

- Plain language. The owner is a physicist. If you use a CS term, say what it means in the same sentence the first time.
- Mark undecided items `TBD`. Do not invent benchmark numbers for Igor, JMP, Makie, or any other existing tool.
