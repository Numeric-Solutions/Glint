# Rules for coding agents working on Glint

These rules apply to every change. If a rule and a request conflict, stop and ask the owner. Do not silently narrow a requirement, a test, a speed budget, or a warning.

## Language, platform, and license

- C++20. No compiler-specific extensions unless the owner agrees.
- Qt 6.12 is the floor for now, for the Widgets GUI. Keep the core data model free of Qt. The floor is no longer forced by a renderer, and may be lowered later. That is TBD.
- Do not use Qt Canvas Painter. The screen renderer is Glint's own drawing layer on NanoVG, behind a Glint renderer interface. Linux first: host that layer in a Qt Widgets OpenGL widget. Qt Quick is not the host.
- GPU drawing is required. There is no software fallback.
- Linux first. macOS and Windows come after Linux is in an OK state. Every decision must keep porting easy: no Linux-only APIs in the core; platform specifics sit behind interfaces.
- MIT license. Every new source file carries the project copyright and is covered by `LICENSE`. NanoVG is zlib-licensed. Keep the whole project MIT. Do not add a GPL renderer.
- Developed independently. Never copy, port, translate, or closely adapt code from NanoVNA-Saver or nanovna-saver-cpp. Those projects are GPL. Looking at published behavior or the owner's notes is fine. Reading their source in order to reproduce it is not.
- Do not add a dependency without checking its license and recording it. See DESIGN.md.
- Julia and Python are equally first-class. Examples and bindings for both go through the plain C API.

## Quality bar

- GCC and Clang, Release, with warnings as errors (`-Werror`). A warning is a failed build.
- Every feature lands with tests in the same PR. A bug fix lands with a test that would have failed before the fix.
- Speed budgets in DESIGN.md are requirements. Benchmarks guard them. If a budget is missed, fix the code or ask the owner to change the budget. Do not delete the benchmark, loosen the assertion, or mark the test skipped to make CI green.
- Absolute speed budgets run on the owner's reference machine, as a self-hosted runner, only on manual trigger or trusted branches, never on fork PRs. GitHub-hosted CI runs relative regression checks for non-GPU work.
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
- Mark undecided items `TBD`. Do not invent benchmark numbers for Igor, JMP, Makie, NanoVG, or any other existing tool.
