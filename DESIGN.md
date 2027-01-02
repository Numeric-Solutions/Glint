# Glint design

Status: design stage. This document is the overview for the owner and for outside reviewers. Detailed specs live in `docs/` and are linked from the sections below. Items marked **TBD** are not decided. Where the owner has not decided, the working rule is: take the best guess, and design it so it can be tweaked easily.

A choice marked **default, revisit if needed** was taken where the two design reviews disagreed, and the owner did not object.

Glint is a planned open-source toolkit for interactive, publication-quality plots. Glint's own code is MIT-licensed. Bundled fonts may ship under their own open font licenses, with notices. The implementation language is C++20. The planned screen path is Glint's own renderer interface, with a GPU backend, hosted in a Qt 6.12 Widgets window on Linux first. Julia and Python are equally primary. Other languages reach Glint through a plain C API.

This design follows the owner's notes and decisions through 1 January 2027, 8:39 PM, and the findings that both design reviews agreed on. It does not invent performance numbers for Igor Pro, JMP, Makie, NanoVG, or any other existing tool. Where those tools are mentioned, the wording follows the owner's own experience, or a cited public source. Two reviewer measurements on the XPS desktop are quoted in the detailed specs and attributed there.

Features outside the first pass are listed in [docs/ROADMAP.md](docs/ROADMAP.md).

## Priorities

These three priorities govern every later choice. When they pull against each other, the design says so, and says how the conflict is kept small. See "Known trade-offs."

1. **Lightning fast.** Startup and interaction. A slow first plot, or a pan that stutters, breaks flow.
2. **A natural user experience everywhere.** Any design choice that fights natural UX must be flagged. Consistency with common desktop rules wins over copying another program exactly.
3. **Super flexible,** so Glint applies to a wide range of applications: C++, Julia, Python, R, data acquisition, and later other hosts.

## 1. Goal

The goal is to restore flow state in data work.

About ten years ago the owner used SAS JMP, Igor Pro, and Excel. Excel was for looking at tables and moving things around. Igor Pro was for signals and images: publication-quality plots, and "crazy fast." JMP was for statistics, and for when he did not yet know what he was looking at. He could plot everything versus everything, lasso a clump of points, and see that selection in every open plot and in the data table. He misses that.

He has been using Makie from Julia. In his words it is "just Okay." The plots do not look as good as Igor. It is "crazy slow, especially the first time you launch it." The interactivity of GLMakie "leaves a lot to be desired." He finds CairoMakie nicer-looking than GLMakie. When he really needs to inspect data or overlay plots, he still exports Julia vectors and jumps into Igor.

He also likes the plots in nanovna-saver-cpp. He called them the best he has seen, and the first time he liked a plot better than Igor Pro. Glint may aim at that kind of look. Glint is developed independently and must never copy or port code from NanoVNA-Saver or nanovna-saver-cpp, which are GPL.

The toolkit should combine:

- Igor Pro's publication-quality, fast plotting of signals and images, and Igor's waves. Arbitrary Igor-style plots are the priority.
- JMP's linked interactive exploration: select in a plot, a legend, or a table, and see the selection everywhere.

It should be usable from C++, Julia, Python, R, and real-time data acquisition. Julia and Python are equally primary, so the project can attract contributors from both.

## 2. What Glint is

Glint is a library plus a few small tools, not a single giant application. Start small and expand. If the work is good enough, it may attract contributors.

Planned pieces:

| Piece | Role |
| --- | --- |
| Core library | Data folders, waves, units, tables, selection, commands, later plots. No window required for the data model. |
| Screen renderer | Glint's renderer interface, with a private GPU backend. |
| Export | PNG by default, plus JPEG, PDF, and SVG. TIFF, EPS, and GIF come later. Screen and export share layout. |
| C API | A shared library with a stable plain C interface. The first C API is data-only. |
| Viewer app | Owns every plot window. Opens plots from a live local connection, and later from HDF5 experiment files. The data table and the Data Browser are windows inside the viewer. |

Code stays in the user's language. Glint plots. Julia, Python, and other languages send commands to the viewer over the live connection. A C++ Qt program may embed the Glint plot widget directly. An HDF5 experiment file restores the workspace from stored data. Opening the file never runs code.

## 3. Speed

Speed is priority 1. Details: [docs/speed.md](docs/speed.md).

When there are few points, draw every point. When a line or a dense trace has many points, reduce the drawing with M4: in each pixel column, for each continuous run, keep the first sample, the minimum, the maximum, and the last sample, in sample order. Preserve gaps, hidden rows, and style changes. Anchor the bins to the data, so panning does not shimmer. Bins follow the axis scale type, including log. Keep a full-data reference path for tests. Hover, lasso, and statistics always use the original samples. Selected points are always drawn individually. Re-decimate at the target resolution for 2× and 4× raster export and for vector export. Budget cache memory.

Scatter markers are drawn with GPU instancing. A density view, when used, is indicated clearly, and the switch uses hysteresis so it does not flicker.

The only official benchmark machine is the owner's XPS desktop. Proposed budgets, the percentile rules, and the split of CPU, GPU, and presentation time are in the speed spec. Fresh viewer start and the first Julia or Python call are measured separately. The budget numbers themselves are still proposals.

## 4. Data model

Details: [docs/data-model.md](docs/data-model.md).

Data lives in folders, in a tree like Igor's. A **wave** is an array plus a persistent ID, a name, x-scaling, units, and a note. A **table** is equal-length waves as columns, with a persistent ID on each row. Plots never require a table. Traces refer to a wave and optionally to a table context. The API addresses objects by path.

Folders belong in step B. IDs stay the same when a name changes or a table is sorted. Sorting changes the view only. Storage order is kept when x is unsorted, so loops and hysteresis traces stay intact. A 2-D wave has coordinates and units for each dimension.

The first element type is `double`. Text, categories, dates, and a missing value distinct from NaN come later.

Selection is linked by row ID within one table. Across tables, linking happens only through an explicit key match. An x-range link applies only within compatible units and coordinate groups. A plain gesture replaces the selection. Shift adds. Ctrl or Cmd toggles. Clicking empty space clears. Muting never applies to an unrelated plot. If one wave is shared by more than one table, Glint warns before an edit.

The default mute style, to try first: blend unselected colors about 70% toward the background, leave opacity unchanged, and draw selected points last with a contrasting outline and markers about 15% larger. Show the selected count and the hidden count. The style is configurable.

Per-row marker, color, hidden, excluded, and labeled live on the table row. Per-trace style lives on the trace. Excluded removes a row from statistics. Hidden removes a row from plots. The two flags are independent. Excluded rows stay visible in plots by default. A labeled row shows a label from a chosen column.

## 5. Units

Details: [docs/data-model.md](docs/data-model.md).

Units are optional. The model distinguishes absent, dimensionless, known, and opaque units from the start. A known unit has SI dimension exponents and a scale factor. Whether exponents may be fractional is **TBD**. Prefix parsing is strict and case-sensitive. Custom units are opaque labels.

Kelvin comes first. Absolute temperature and a temperature difference are distinguished from the start. Degrees Celsius and degrees Fahrenheit come later, following the Unitful and Pint model.

## 6. Plots

Details: [docs/plots.md](docs/plots.md).

The first plot is XY. It supports Igor-style overlays: dozens of traces, a trace moved to another axis, per-trace scale and offset, and waves of different lengths on the same x range.

The owner added nine items to the first pass on 1 January 2027, 8:39 PM. The data model and the axis model include them from the start:

- Axis settings, including linear or log scale, reversed axes, major and minor grids, and the tick options listed in the plot spec. Scale type affects ticks, pan and zoom, and M4 binning.
- Error bars from error waves, with separate plus and minus values in y and in x, or a constant or a percentage.
- Cursors A and B, with a readout of the exact values and the A-B differences. The A-B range is available through the API and the live connection.
- Data folders. See section 4.
- Copy the plot to the clipboard, as raster and as vector where the platform allows.
- Physical figure size and aspect ratio, in inches, centimetres, or points.
- Trace display modes: lines, markers, lines and markers, dots, sticks, bars, and fill to zero or to another trace. Each trace chooses whether to break a line at NaN or missing values, or to connect across them.
- Tags on a data point, and a labeled row state that shows labels from a column.
- Legend symbols that match each trace's line and marker style, and update when the style changes.

Plot types outside the first pass are on the [roadmap](docs/ROADMAP.md).

## 7. Interactivity

Details: [docs/interaction.md](docs/interaction.md).

The wheel zooms at the pointer. Space+drag or middle-drag pans. Left-drag selects. Double-click on empty space autoscales. Toolbar modes cover trackpads. Escape cancels. Alt is not used for subtract, because Linux window managers use Alt+drag.

A legend click selects. A drag moves the legend, after a small threshold. A double-click configures it and does not leave a stray selection.

Cursors A and B attach to trace points and move by drag and by keyboard.

The table corner follows the standard spreadsheet convention: the corner selects all, and Escape or a click on empty space clears. In-place editing with a live preview is the default.

## 8. Linked views

```
        Table rows  (IDs, selected, hidden, excluded, labeled, marker, color)
              ^
              |
     shared Selection   (row IDs in one table; x-range within compatible units)
              ^
     +--------+--------+
     |        |        |
   Plot A   Plot B   Legend / table / Data Browser
```

Any view can change the selection. All related views read it. An unrelated plot is left alone. With nothing selected, every view draws normally.

## 9. Real-time data

Details: [docs/live-data.md](docs/live-data.md).

Acquisition publishes complete, numbered blocks from a preallocated pool. A block is reused only after it is released. Lost samples are counted. Finite storage cannot promise lossless acquisition if the reader stalls without limit. A ThreadSanitizer job is added later.

## 10. Rendering and export

Details: [docs/rendering.md](docs/rendering.md).

Glint does not use Qt Canvas Painter. Layout talks to Glint's renderer interface. That interface works on whole series, marker batches, images, glyph runs, and clips. GPU backends stay private behind it.

Whether the Linux host is an OpenGL widget or a QRhi widget is decided after experiment A. QRhi is cross-platform, and Qt documents limited compatibility guarantees for it across Qt versions. OpenGL is stable on Linux and deprecated on macOS.

NanoVG's upstream README says the project is not actively maintained. Glint vendors a pinned, reviewed copy, keeps the zlib notice, and owns patches. nanovgXC, also zlib and with dashed strokes, is evaluated before that copy is locked.

**Default, revisit if needed.** Text uses HarfBuzz and FreeType behind a small Glint text interface, with one bundled default font. FreeType is used under the FreeType License. Text measurement lives in the shared layout code.

Inline LaTeX math, if implemented, follows matplotlib's mathtext scope. Glint does not ship MicroTeX's default resource bundle: `res/greek` and `res/cyrillic` carry GPLv3 license texts. Candidates are MicroTeX's `openmath` branch with OpenType math fonts, or a small Glint engine using HarfBuzz math and STIX Two Math. A literal dollar sign is escaped. Invalid math shows the raw text.

The export dialog is modeled on Igor's Save Graphics File dialog. It offers same-as-window or a custom size, PNG, JPEG, PDF, or SVG, color on or off, 1×, 2×, or 4× screen resolution or an explicit DPI, a file name, and overwrite. The buttons are Save, Copy to Clipboard, and Show command. Show command uses the one action catalog. The dialog is non-modal where practical.

PNG is the default raster format. 1× means the plot's physical pixel size. Candidate export libraries are listed in the rendering spec and must be rechecked before adoption. GIF is still images only, lowest priority, and may be dropped.

Screen drawing uses the GPU. Headless export and CI correctness tests need a path of their own, such as Mesa software OpenGL.

## 11. Interop

Details: [docs/interop.md](docs/interop.md).

One catalog of commands is used by the GUI, the API, the live protocol, and the command line. That catalog gives recorded Julia or Python history, and undo and redo.

The C API uses opaque handles with retain and release, a version query, explicit structure sizes, explicit string lengths, status codes, and per-thread error text. C++ exceptions are caught at the boundary. Inputs are copied by default. Objects are addressed by path.

The live connection is a local socket, restricted to the current user, with a fixed header, a small JSON description, and raw binary arrays. It has a version handshake, error replies, and chunking. If the viewer falls behind, plot updates may merge. Data never silently vanishes. The socket works over SSH forwarding. Shared memory is added only if measurement shows that copying dominates. The A-B cursor range can be read through this connection.

Arrow is an optional input path for tables. It is not the internal model. Pointers are never sent on the socket.

An experiment is one HDF5 file. The workspace layout is a versioned JSON document inside that file: plots and the waves they show, axes, styles, annotations, window sizes and positions, docking, table windows, and command history. Restoring reads the JSON and rebuilds the workspace. It never runs code. Command history is saved for reading and copying, and is never replayed automatically. A missing wave produces a clear note, not a failure. The layout can be exported as JSON for hand reading or editing. Start-up scripts remain an optional extra, run only on explicit user action, with protection against applying them twice.

## 12. Repository structure

Proposed layout, filled in as milestones land:

```
DESIGN.md
AGENTS.md
LICENSE
README.md
docs/                   detailed specs and the roadmap
CMakeLists.txt
include/glint/          public C++ headers, later
include/glint_c/        public C headers, later
src/core/               folders, waves, units, tables, selection, commands
src/plot/               layout, display list, axes, text measurement
src/render/             renderer interface
src/render_gpu/         private GPU backend
src/export/             PNG, JPEG, PDF, SVG, and others
src/capi/               C API
apps/viewer/            viewer, plot windows, table window, Data Browser
bench/
tests/
```

The first implementation PR, if the owner approves, should still be small. The tree above is the destination, not a demand to create empty folders now.

The repository currently has only a placeholder library and one trivial test, so CI has something to build. That placeholder is not the start of the plotting library.

Core code uses portable C++ and standard library facilities. Linux-only APIs do not belong in the core. Platform specifics sit behind interfaces.

## 13. License and independent development

Glint source is MIT. Copyright (c) 2027 Numeric Solutions LLC.

The owner decided: develop independently, and keep Glint's own code MIT. Bundled fonts may ship under their own open font licenses, such as the SIL Open Font License or the GUST Font License, with notices.

Consequences that follow from public license texts, not from legal advice:

- Qt Core, Gui, and Widgets are available under LGPL-3.0 or a commercial Qt license. A distribution that uses Qt under the LGPL must ship the LGPL notices, and must let the user replace the Qt libraries. In practice that means dynamic linking, or another arrangement that still allows replacement. The exact packaging is **TBD**.
- NanoVG is zlib-licensed. Keep the notice. Mark altered sources as altered.
- HarfBuzz is Old MIT. FreeType, under the FreeType License, asks for a credit in the documentation.
- HDF5's BSD-style license is compatible with MIT, with the usual notice.
- The Arrow C Data Interface is published under the Apache License 2.0. That matters only if Arrow is used.
- Export libraries are candidates only. Each must be rechecked before adoption.
- MicroTeX's default `res/greek` and `res/cyrillic` resources carry GPLv3 license texts. Glint does not ship that bundle.
- Qt Canvas Painter is GPL-3.0 or commercial. Glint does not use it.

NanoVNA-Saver and nanovna-saver-cpp are GPL. Glint does not copy or port their code.

## 14. Milestone plan

**Default, revisit if needed.** Small PRs, one at a time. Split each big step into small PRs. Each PR that adds behavior adds tests. Speed iterations that claim a budget are measured on the XPS desktop.

The nine first-pass items from 8:39 PM are placed here. Features on the roadmap are not in this table.

| Step | Work | Why this order |
| --- | --- | --- |
| 0 | Planning: design, license, agent rules, placeholder CI. | Owner and reviewer reading before library code. |
| A | Short throwaway experiments: OpenGL widget versus QRhi widget, startup time and frame time; text; viewer startup time. Record the results. Do not keep the throwaway code as the library. | The GPU host and the startup tactics should follow a measurement. |
| B | Data folders, Wave, Table, persistent IDs, units, labeled row state, and the stored axis, trace, error-bar, and figure-size models. `double` first. No GUI. Tests. | Everything else stores this model. Folders belong here. |
| C | M4 reduction, including log-axis bins, tested against drawing every point. Cache budget. No GUI. | Speed is priority 1. The XY plot must not be written against a path that later has to be torn out. |
| D | Minimal XY plot: linear and log axes, trace display modes, legend symbols that match the trace, figure size, plus a tiny SVG writer. | First visible plot, and the shared-layout check, before files. |
| E | Local socket protocol, with Julia and Python `plot(y)`. The protocol can carry a cursor range once cursors exist. | Owner decision: the live connection and a minimal plot come before HDF5. |
| F | Selection, muting, the table window, cursors A and B, and labeled rows on the plot. | Linked interaction, after a plot and a live path exist. |
| G | HDF5 experiment files, including the versioned workspace JSON. Open restores data and layout. Scripts run only on explicit action. | Files after the live plot already works. |
| H | Export dialog, clipboard copy, PDF and PNG, error bars, tags, the remaining axis settings and axis dialog, and the small annotation layer. Then real-time buffers and later C API plotting. | Publication output and the remaining first-pass tools. |

Data-only C API work can land with step B, in its own small PRs, because Julia and Python need it before `plot(y)`.

## 15. Testing and CI

Already required:

- Linux CI.
- GCC and Clang, Release, `-Werror`.
- A separate job with AddressSanitizer and UndefinedBehaviorSanitizer, leak detection on (`detect_leaks=1`).

When the library exists:

- Unit tests for folders, waves, units, tables, selection, M4 against the full-data reference, commands, layout restore from JSON, and layout. These are what GitHub-hosted CI must run.
- A headless drawing path for CI correctness tests.
- Optional non-blocking relative timing on GitHub-hosted CI.
- Official speed budgets and plot-look checks on the XPS desktop only.
- A ThreadSanitizer job later, for the live-data path.

CI does not yet install Qt or a GPU backend. The placeholder does not need them. The first GUI PR adds Qt 6.12 to CI.

## 16. Owner decisions

Each item is resolved unless a leftover detail is marked **TBD**.

1. **Renderer license. Resolved.** Do not use Qt Canvas Painter. Keep Glint's own code MIT. The GPU backend stays behind Glint's renderer interface.
2. **Qt version floor. Resolved.** Qt 6.12 is the floor.
3. **GPU screen. Resolved.** The screen path draws on the GPU. Headless export and CI use a separate path.
4. **Host. Resolved.** Qt Widgets, not Qt Quick. OpenGL versus QRhi waits for experiment A.
5. **Python priority. Resolved.** Julia and Python are equally primary.
6. **Plot windows. Resolved.** Plot windows live only in the viewer. Other languages use the live connection. A C++ Qt program may embed the plot widget.
7. **Fonts. Resolved.** Glint code stays MIT. Bundled fonts may use their own open font licenses, with notices.
8. **Files and scripts. Resolved.** Opening an experiment file never runs code. Saved state restores from data. Scripts run only on explicit action, with double-apply protection.
9. **Workspace layout. Resolved.** The layout is versioned JSON inside the one HDF5 experiment file. Restore rebuilds the workspace from that JSON. Command history is saved for reading and copying, and is never replayed automatically. A missing wave produces a note. Layout can be exported as JSON.
10. **File order. Resolved.** The live connection and a minimal `plot(y)` come before HDF5. HDF5 remains the primary file format once files are added.
11. **Export. Resolved in outline.** PNG is the default raster format. GIF is lowest priority. The export dialog follows the owner's Save Graphics File model. Raster export has 1×, 2×, 4×, and arbitrary DPI. Libraries are candidates until rechecked.
12. **Table corner. Resolved.** Spreadsheet convention: corner selects all; Escape or empty space clears.
13. **First-pass features. Resolved.** The nine items in section 6 are in the first pass. Other features are on the roadmap.
14. **Windows and macOS. Resolved.** Linux first. macOS and Windows after Linux is in an OK state.
15. **Markers and colors. Resolved.** Per-row overrides live on the table row. Per-trace style lives on the trace.
16. **Excluded and hidden. Resolved.** Excluded removes a row from statistics. Hidden removes a row from plots. The two flags are independent. Excluded rows stay visible in plots by default. A per-plot option to hide them is **TBD**.
17. **Benchmark machine. Resolved.** The XPS desktop is the only official benchmark machine. The proposed budget numbers still need a yes or a change.
18. **Scatter density. Resolved.** A density view when zoomed out is accepted. The switch rule is **TBD**.
19. **Table tool. Resolved.** The table and the Data Browser are viewer windows.
20. **First C API. Resolved.** Data-only.
21. **Element types. Resolved.** `double` first.
22. **Live transport. Resolved in outline.** Local socket first. Shared memory only if copying is measured to dominate.
23. **Waves and tables. Direction set.** Data folders, persistent IDs, table context on traces, shared-wave warning. Padding is **TBD**.
24. **Selection and muting. Direction set.** Linked by row ID within a table. Default mute style is the 70% blend described above, configurable.
25. **Units. Direction set.** Absent, dimensionless, known, and opaque are distinct. Kelvin first. Absolute temperature and difference distinguished from the start.
26. **Scripting. Direction set.** BYOL first. One command catalog. History spelling is **TBD**.

Defaults, revisit if needed: HarfBuzz plus FreeType; milestone order A through H; GPU host chosen after experiment A.

## 17. Known trade-offs

- **Speed versus flexibility.** A wide API and many input formats can slow startup if everything loads at once. The core stays small. Extra formats and language wrappers load when used. M4 and caches keep interaction cost tied to the screen.
- **Speed versus UX.** Muting, linked selection, cursors, and a Data Browser add work on each click. That work uses the shared selection and cached geometry, and it stays inside the interaction budget. If a UX feature would miss the budget, that conflict is flagged.
- **Flexibility versus UX.** Many options can make the default path harder. Defaults follow common desktop rules. Extra power sits behind commands, settings, and the API.
- **Owning the drawing layer versus using a toolkit painter.** Owning the layer costs more design work. It keeps Glint's code MIT, and it leaves room for legends and export.
- **One viewer process versus a plot inside every language.** Keeping plot windows in the viewer makes Julia and Python share one fast window. A C++ Qt program can still embed the widget.
- **A full first pass versus a small first plot.** The nine added items widen the first pass. The models store them from the start, and the drawing lands in small PRs.

## 18. Still open

- The proposed speed-budget numbers, including fresh start and first language call.
- M4 test tolerance, cache-memory budget, and cache level spacing.
- M4 behavior when a trace connects across NaN or missing values.
- How a log axis draws zero or negative samples.
- Scatter density counts and hysteresis.
- Whether unequal-length waves can form a table by padding.
- Purpose of column selection.
- Whether Escape also clears the selection.
- Legend drag threshold.
- Cursor keyboard bindings, and whether more cursor pairs exist.
- Default label text when no label column is chosen.
- Whether a plot can hide excluded rows. JMP's documentation conflicts: the JMP 19.2 row-states page says excluded points still appear in plots, and the JMP 19.2 Graph Builder page says excluded rows are left out of the display. Glint keeps excluded rows visible by default.
- Line join used on noisy traces.
- How units cross the C API.
- Data-folder path separator, and HDF5 group names.
- Fractional unit exponents.
- Custom-unit prefix rule.
- Spelling of temperature-difference units.
- Live protocol field layout.
- Command-history language and spelling.
- Undo history limit.
- Double-apply protection for start-up scripts.
- Whether an edited layout JSON file can be imported.
- Which NanoVG copy is vendored.
- Which GPU host experiment A selects.
- Headless CI drawing path.
- Bundled default font.
- LaTeX engine and math subset.
- Export library versions, rechecked before adoption.
- Clipboard formats on each platform.
- Qt LGPL packaging.
- Schema rules for reading an older Glint file.
- Physical size of 1× when the plot follows the window and is not on screen.
- Whether a custom export size is remembered as the figure size.

## 19. For reviewers

Two design reviews were done, by Claude Opus 5.6 and GPT-6.3 Astra. Findings both reviews agreed on are applied in this document and in `docs/`. The owner then decided the items marked resolved below.

1. **Renderer and drawing layer.** Answered in part. The renderer interface stays, and it works on series, marker batches, images, glyph runs, and clips. OpenGL versus QRhi is still open until experiment A. NanoVG is vendored as a pinned copy. nanovgXC is still to be evaluated.
2. **Text shaping.** Answered as a default, revisit if needed: HarfBuzz plus FreeType. The Qt text alternative is noted.
3. **LaTeX math in labels.** Answered in part. mathtext scope is kept. MicroTeX's default resource bundle is not shipped. The engine choice is still open: `openmath` with OpenType math fonts, or a small Glint engine with STIX Two Math.
4. **Live connection transport.** Answered. Local socket first, current user only, shared memory only if copying dominates.
5. **Arrow as table interchange.** Answered. Optional input path, not the internal model, never send pointers.
6. **Export libraries and licenses.** Answered as candidates. Versions and license texts must be rechecked before adoption. Qt LGPL distribution duties are now listed. The export dialog itself is an owner decision.
7. **Default muting style.** Answered as a default to try: about 70% blend toward the background, unchanged opacity, selected points last with outline and about 15% larger markers.
8. **Anything else that looks missing.** The reviews added M4, instancing, persistent IDs, the command catalog, undo, C API rules, live-protocol rules, ring-buffer wording, benchmark method, and interaction details. Those are applied. The owner later added workspace JSON, the nine first-pass features, the export dialog, and the roadmap. Items in "Still open" remain.

## 20. Concepts to settle early

### A. Waves, tables, and data input

Updated in [docs/data-model.md](docs/data-model.md). Remaining discussion: padding, later column types, unsorted-x lookup, and the path separator.

### B. Scripting model

BYOL first. One command catalog. Scripts in experiment files run only on explicit action. Command history in the layout is saved and not replayed. Remaining discussion: command spelling, and how a Jupyter connection attaches.

### C. Drawing layer

Working guess in [docs/rendering.md](docs/rendering.md) and [docs/plots.md](docs/plots.md). Remaining discussion: experiment A, the vendored NanoVG copy, the default font, and the LaTeX engine.

### D. Units

Updated in [docs/data-model.md](docs/data-model.md). Remaining discussion: fractional exponents, C API crossing, and difference-unit spelling.

### E. File formats

Live connection first. HDF5 after that. The workspace layout is versioned JSON inside the HDF5 file. Opening a file never runs code. Remaining discussion: schema versioning rules, and whether edited layout JSON can be imported.

## 21. Terms used in this document

| Term | Meaning |
| --- | --- |
| ABI | The binary shape of a library interface: which functions exist and how arguments are passed. |
| API | The functions a programmer calls. |
| Apache Arrow | A columnar format for tables. Optional input for Glint, not the internal model. |
| Benchmark | A timed test. Official Glint speed numbers are judged only on the XPS desktop. |
| BYOL | Bring your own language: the user writes code in Julia, Python, or another language, and Glint plots. |
| CI | Continuous integration: GitHub builds and tests each pull request. |
| Cursor | A marker attached to a point on a trace. Cursors A and B also define a range. |
| Data folder | A named node in the tree that holds waves, tables, and other folders. |
| Display list | A list of drawing commands produced by layout, consumed by a renderer. |
| DPI | Dots per inch: how many pixels an exported raster image uses for each inch of page. |
| GPU instancing | Sending one marker shape to the GPU and drawing it at many positions. |
| HDF5 | A file format for scientific data, with groups and datasets inside one file. |
| Hysteresis | Using two different thresholds, so a value near the boundary does not flicker between two modes. |
| M4 | Keeping the first, minimum, maximum, and last sample of each continuous run in each pixel column. |
| NanoVG | A small GPU vector drawing library, zlib-licensed. Upstream says it is not actively maintained. |
| Persistent ID | An identifier that stays the same when a name or a sort order changes. |
| QRhi | Qt's rendering hardware interface, with limited compatibility guarantees across Qt versions. |
| Ring buffer | Here, a fixed pool of blocks. A block is reused only after it is released. |
| Tag | A label attached to one data point on a trace. |

## 22. Sources

Owner's notes, follow-up, and decisions of 1 January 2027, including the 7:41 PM, 8:18 PM, and 8:39 PM decisions, and the owner's screenshot of Igor's Save Graphics File dialog. Design-review findings agreed by both reviews, as summarized for the previous update. NanoVG README and `LICENSE.txt` from memononen/nanovg, including "This project is not actively maintained." NanoVG author reply on GitHub issue 482: "NanoVG does not support drawing dashed lines." nanovgXC README from styluslabs/nanovgXC. Qt 6.12 QRhi documentation, for the limited compatibility guarantee. FreeType license page. HarfBuzz `COPYING`. HDF5 license text. Qt licensing, for Canvas Painter and for LGPL use. Apache Arrow C Data Interface documentation. Unitful.jl and Pint temperature documentation. Wolfram Language temperature documentation. MicroTeX README, `LICENSE`, and `res/greek/LICENSE` and `res/cyrillic/LICENSE`, which are GPLv3 texts. XITS, Latin Modern Math, and STIX Two Math license pages. libpng, libjpeg-turbo, giflib, libHaru, and PDF-Writer license pages. Matplotlib mathtext documentation. Igor Pro public documentation: data folders, graphs and cursors, `ErrorBars`, `Tag`, and `SavePICT`. JMP 19.2 public documentation: row states, and Graph Builder on hidden and excluded rows.

No performance figures in this document are taken from Igor Pro, JMP, Makie, or NanoVG. The two XPS figures quoted in `docs/` are reviewer measurements of throwaway tests, not Glint measurements.
