# Rules for coding agents working on Glint

These rules apply to every change. If a rule and a request conflict, stop and ask the owner. Do not silently narrow a requirement, a test, a speed budget, or a warning.

## Priorities

1. Lightning fast: startup and interaction.
2. A natural user experience everywhere. Flag any design choice that fights natural UX.
3. Super flexible, so Glint applies to a wide range of applications.

When these pull against each other, say so. Do not hide a UX or speed cost.

## Language, platform, and license

- C++20. No compiler-specific extensions unless the owner agrees.
- Qt 6.12 is the floor for the Widgets GUI. Keep the core data model free of Qt.
- Do not use Qt Canvas Painter. Layout uses Glint's renderer interface. GPU backends stay private behind that interface. Qt Quick is not the host. OpenGL versus QRhi is decided after experiment A in DESIGN.md.
- Screen drawing uses the GPU. Headless export and CI correctness tests use a separate path.
- Linux first. macOS and Windows come after Linux is in an OK state. Every decision must keep porting easy: no Linux-only APIs in the core; platform specifics sit behind interfaces.
- Glint's own code is MIT. Every new source file carries the project copyright and is covered by `LICENSE`. Bundled fonts may ship under their own open font licenses, with notices. NanoVG is zlib-licensed. Keep the zlib notice. Do not add a GPL renderer. Do not ship MicroTeX's default `res` bundle.
- Export libraries must be license-compatible with MIT: permissive, or LGPL only via dynamic linking where unavoidable. Do not add an export library until its license is reviewed. PNG is the default raster format. GIF is lowest priority.
- Inline LaTeX math, if implemented, must not require a TeX installation for the default path. Math layout draws through Glint's renderer interface.
- Text, as the current default, uses HarfBuzz and FreeType behind Glint's text interface. Use FreeType under the FreeType License.
- Developed independently. Never copy, port, translate, or closely adapt code from NanoVNA-Saver or nanovna-saver-cpp. Those projects are GPL. Looking at published behavior or the owner's notes is fine. Reading their source in order to reproduce it is not.
- Do not add a dependency without checking its license and recording it. See DESIGN.md.
- Julia and Python are equally first-class. Examples and bindings for both go through the plain C API. The C library includes one small socket client shared by both languages. It opens no window. Plot windows live in the viewer. The viewer's data tree is the master copy.
- Opening an experiment file never runs code. The workspace layout is versioned JSON inside the HDF5 file. Restoring reads that JSON. Command history is never replayed automatically. Start-up scripts run only on explicit user action.
- First-pass plot features are listed in DESIGN.md, `docs/plots.md`, and `docs/cursors.md`. Do not pull a roadmap item into the first pass unless the owner says so. Free cursors are not planned. The first element type is `double`. One UTF-8 text column, treated as categories, lands before step F.
- Long traces use M4 reduction, as specified in `docs/speed.md`. Hover, lasso, cursor readout, and statistics use the original samples.
- The first Escape cancels the current gesture. The next Escape clears the selection.

## Quality bar

- GCC and Clang, Release, with warnings as errors (`-Werror`). A warning is a failed build.
- Every feature lands with tests in the same PR. A bug fix lands with a test that would have failed before the fix.
- Speed budgets in DESIGN.md and `docs/speed.md` are requirements. The XPS desktop is the only official benchmark machine. Iterations that claim a budget are tested there. If a budget is missed, fix the code or ask the owner to change the budget. Do not delete the benchmark, loosen the assertion, or mark the test skipped to make a result look green.
- GitHub-hosted CI runs correctness tests. It may run relative timing, and that timing must not block the pull request.
- Do not weaken, skip, or delete a test to get a change merged. If a test is wrong, fix the test and explain why in the PR.
- Sanitizer builds (ASan and UBSan, leak detection on) must stay clean.

## How to land work

- Small PRs, one at a time. Follow the milestone order in DESIGN.md unless the owner reorders it.
- One PR does one job. Do not mix a refactor, a feature, and a drive-by cleanup.
- Do not start the next milestone while the previous PR is still open, unless the owner says to.
- Do not write the plotting library until the owner has asked for implementation.

## Julia

- In Julia code (examples and bindings), a function that returns a value uses an explicit `return`.

## Writing

- Plain language. The owner is a physicist. If you use a CS term, say what it means in the same sentence the first time.
- Mark undecided items `TBD`. Do not invent benchmark numbers for Igor, JMP, Makie, NanoVG, or any other existing tool.
- Where the owner has not decided, take the best guess and design it so it can be tweaked easily.
