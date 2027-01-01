# Glint design

Status: design stage. This document is for the owner to review before any library code is written. Items marked **TBD** are not decided.

Glint is a planned open-source toolkit for interactive, publication-quality plots. The source is MIT-licensed. The implementation language is C++20. The planned screen renderer is Qt 6.12's QCanvasPainter. Other languages reach Glint through a plain C API.

This design is based on the owner's notes and on decisions already made with him. It does not invent performance numbers for Igor Pro, JMP, Makie, or any other existing tool. Where those tools are mentioned, the wording follows the owner's own experience.

## 1. Goal

The goal is to restore flow state in data work.

About ten years ago the owner used SAS JMP, Igor Pro, and Excel. Excel was for looking at tables and moving things around. Igor Pro was for signals and images: publication-quality plots, and "crazy fast." JMP was for statistics, and for when he did not yet know what he was looking at. He could plot everything versus everything, lasso a clump of points, and see that selection in every open plot and in the data table. He misses that.

He has been using Makie from Julia. In his words it is "just Okay." The plots do not look as good as Igor. It is "crazy slow, especially the first time you launch it." The interactivity of GLMakie "leaves a lot to be desired." He finds CairoMakie nicer-looking than GLMakie. When he really needs to inspect data or overlay plots, he still exports Julia vectors and jumps into Igor.

He also likes the plots in nanovna-saver-cpp. He called them the best he has seen, and the first time he liked a plot better than Igor Pro. Glint may aim at that kind of look. Glint is developed independently and must never copy or port code from NanoVNA-Saver or nanovna-saver-cpp, which are GPL.

The toolkit should combine:

- Igor Pro's publication-quality, fast plotting of signals and images, and Igor's waves.
- JMP's linked interactive exploration: select in a plot, a legend, or a table, and see the selection everywhere.

It should be usable from C++, from Julia (the primary language), from Python, and from real-time data acquisition.

Speed is the top requirement. The owner was direct: startup must be fast, and using the tools must feel fast. "You can't get into a good flow-state with slow tools."

## 2. What Glint is

Glint is a library plus a few small tools, not a single giant application. Start small and expand. If the work is good enough, it may attract contributors.

Planned pieces:

| Piece | Role |
| --- | --- |
| Core library | Waves, units, tables, selection, later plots. No window required for the data model. |
| Screen renderer | Draws plots with QCanvasPainter on the GPU. |
| Vector export | PDF and SVG for publication, with the same look as the screen. |
| C API | A shared library with a stable plain C interface. |
| Viewer app | Opens plots from HDF5 experiment files, or from a live local connection (for example from Julia). |
| Table tool | Maybe. A data-table viewer and editor. **TBD** whether this is its own app or a window inside the viewer. |

Julia code stays in Julia. Glint plots. The owner wants either a direct call from Julia, or an HDF5 file that a compiled Glint tool opens.

## 3. Speed

Speed is a requirement, not a hope. A slow first plot, or a pan that stutters, breaks flow.

### 3.1 Rules that follow from that

- Do not draw more than the screen can resolve. A monitor has a fixed number of pixels. Drawing a million points into one pixel column cannot show more than that column can display.
- When there are few points, draw every point. The owner wants all data points plotted, as Igor does, and he said that makes a huge difference.
- When there are many points, use min/max-per-pixel-column decimation (explained below). The picture must be visually identical to drawing every point, for a line or a dense trace.
- Huge data keeps cached summaries, so pan and zoom do not rescan the whole array every frame.
- Interactions that the user is doing right now (pan, zoom, hover, selection) run on the GUI thread and must stay inside the frame budget. Heavy work (loading a large file, rebuilding a cache) must not freeze that thread.

### 3.2 Decimation, in plain language

Take one vertical strip of the plot, one pixel wide. Collect every sample whose x position falls in that strip. Keep only the smallest y and the largest y in that strip, and draw a vertical stroke between them. Repeat for every pixel column.

Why this matches drawing every point: a pixel column can only show a vertical span. The minimum and the maximum are exactly that span. Extra points in between would paint the same pixels.

When a column holds zero, one, or two points, draw those points. Do not invent a summary.

Scatter plots are different. Two points can share a column and still both need to be seen, if they are far apart in y and the marker matters. For scatter, the first version draws every point while the count is modest, and switches to a documented density or binning method when it is not. The exact scatter rule is **TBD**, and it needs a visual test, not only a speed test.

Cached levels: for a long wave, also store min/max summaries at coarser steps (for example every 2, 4, 8, ... samples). Zoomed out, the renderer reads a coarse level. Zoomed in, it reads a finer level or the raw samples. Building those summaries is a one-time or incremental cost, not a per-frame cost.

### 3.3 Proposed budgets

These numbers are proposals for the owner to accept or change. They are not measurements of Glint, and they are not measurements of Igor, JMP, or Makie. Glint does not exist yet.

A **benchmark** is a small program that times one operation and fails if the time is over the budget. Benchmarks run in CI (the automatic build on GitHub) on a named machine class, so a later change cannot quietly make Glint slow.

Reference machine for the budgets: **TBD**. Until that is named, CI records timings and fails only on gross regressions (for example more than 2× a stored baseline). Once the owner names the machine, the budgets below become hard limits.

| Budget | Proposed limit | How it is measured |
| --- | --- | --- |
| Cold start to first plot | 300 ms | Start the viewer process with a small saved plot (about 1 000 points, one trace). Stop the clock when the first frame that contains the plot has been presented. "Cold" means the process was not already running. OS file cache may be warm; the benchmark records that. |
| Warm interaction frame | 8 ms of Glint work, and the frame still presented within 16.7 ms | Pan or zoom a plot of 8 traces × 1 000 000 points on a 1920×1080 plot area. Time the data prep plus draw submission. 16.7 ms is one frame at 60 Hz. |
| Same, heavier overlay | 16 ms of Glint work | 24 traces × 1 000 000 points, same area, pan and zoom. |
| Hover | 4 ms | Move the pointer; find the nearest point or trace and update the readout. |
| Linked selection | 16 ms | Lasso about 10 000 points; update selection and refresh every open view of that table (two plots and one table, in the benchmark). |
| Live append | 1 000 000 samples/s sustained into the ring buffer, plot still interactive | A producer thread appends; the plot shows the latest window. Count dropped samples. The budget is zero drops at that rate on the reference machine. |
| Live plot update | same frame budget as warm interaction | While appending, pan and zoom still meet the frame budget. |

"Cold start" includes process start, loading the libraries Glint needs, and the first plot. It does not include installing Glint.

If a budget is missed, the fix is faster code or an explicit owner decision to change the budget. Weakening the benchmark is not a fix.

### 3.4 What "feel instant" means in the code

- Startup does not compile shaders or scan fonts on the first interaction if that work can be done once, earlier, or cached. Exact startup tactics are **TBD** after the first viewer exists and can be timed.
- Pan and zoom change a transform. They do not rebuild the wave.
- Decimation and cache lookup are proportional to the visible columns and the chosen cache level, not to a full redraw of every sample when the wave is huge.
- The live path does not take a lock that the acquisition thread can block on for a long time. See section 9.

## 4. Data model

The data model comes first. Plots, tables, the C API, and HDF5 files all sit on it. If the model is wrong, every later piece inherits the mistake.

### 4.1 Wave

A **wave** is Igor's name for the standard array. Glint uses the same word.

A wave holds:

- A 1-D or 2-D array of numbers. The element type is **TBD**; the default proposal is IEEE 64-bit float (`double`), with other types added only when a use case needs them.
- An optional name.
- An optional note (free text).
- Optional units for the values, and optional units for the x axis. See section 5.
- Cached statistics: at least count, minimum, maximum, mean. Whether standard deviation and others are cached is **TBD**. The owner thinks Igor computes wave statistics at creation and stores them, and he said he could be wrong about that. Glint will compute them when the wave is created or changed, store them on the wave, and recompute when the data change. A benchmark will check that reading a cached statistic does not rescan the array.

X axis, two forms, matching the owner's notes:

1. **Uniform x-scaling.** The wave stores `x0` (the x of index 0) and `dx` (the spacing). Then `x(i) = x0 + i * dx`. A single y-value array can carry both x-scaling and y-scaling. The x-scaling must be uniform. This is the Igor rule the owner described.
2. **Paired x-wave.** The user supplies a separate wave of x values, same length. The x values need not be uniform. They should be sorted for fast lookup; if they are not sorted, Glint either sorts an index or documents that `(x)` interpolation requires sorted x. The choice is **TBD**.

Access, as in Igor:

- `[i]` returns the y value at integer index `i`. Out of range is an error, not a wrapped index.
- `(x)` returns the interpolated y value at scaled coordinate `x`. `x` need not be an integer, and need not land on a sample. The default interpolation is linear between the two neighboring samples. Other interpolation methods are **TBD**.
- For a uniform wave, `(x)` uses `x0` and `dx`. For a paired x-wave, `(x)` searches the x wave.

2-D waves are in the model from the start, because images and heat maps need them. The first plots can ignore 2-D until that milestone.

### 4.2 Table

A **table** is a set of columns. Each column is a wave. Rows line up across columns: row `i` is index `i` in every column. That is the JMP picture, and it is what linked selection needs.

Each row has state, stored on the table, not copied into every plot:

- selected
- hidden
- excluded
- marker
- color

Hidden means "do not draw this row." Excluded means "leave this row out of fits and statistics," even if it is still drawn. The exact drawing of excluded rows is **TBD** (JMP users will have an expectation here; the owner should say what he wants).

A wave can exist without a table. A table is how several waves share row identity.

### 4.3 Selection

There is one shared **selection** model. A selection is a set of rows (or, for a lone wave, a set of indices).

Selecting in any plot, legend, or table updates that shared model. Every other open view of the same data highlights the selected rows and mutes the rest. The owner described this as insanely powerful, and as the thing that let him understand confusing data quickly.

Mute means the unselected points stay visible but quieter (lower opacity or a gray). The exact mute style is **TBD**.

Selection can be replaced, added to, or subtracted from. The modifier keys are **TBD**.

### 4.4 Where markers and colors live

The owner was unsure. In JMP, once he got used to it, markers and colors were attached to rows of the data table. He could open the table, select rows, and see those rows highlighted in every plot. He could hide a row or change its marker or color, and that helped when the data were confusing. He asked whether Glint should copy this.

**Recommendation:** put per-row marker, color, hidden, and excluded on the table row, as JMP does. Put per-trace style (the color and marker used when a row has no override) on the trace.

Why:

- The owner's use case is several plots of the same data. If the marker lived on one trace, the other plots would not see it.
- Linked selection already needs row identity on the table. Marker and color are the same kind of per-row fact.
- Igor-style overlays still work: a trace can have its own default color, line, and marker. A row override wins only when that row sets one.

A plot that is not tied to a table (a single wave, Igor-style) uses the trace style only.

This recommendation is for the owner to accept or reject. It is not implemented yet.

## 5. Units

Units are optional. A wave with no units is valid. The owner does not want to go overboard. He does want the library to be unit-aware.

Representation, kept small:

- A **dimension vector**: seven exponents, one for each SI base dimension (mass, length, time, electric current, temperature, amount of substance, luminous intensity). Length in metres is `(0, 1, 0, 0, 0, 0, 0)`. Frequency is time to the power −1.
- A **scale factor** to SI. One millimetre is length with scale `0.001`.

That is enough to know:

- `1/s` is the same dimension as `Hz`
- `1000 mm` equals `1 m`
- `N·m` is the same dimension as `J`

Default axis labels include the unit when the wave has one. Example: `Voltage (mV)`. The user can replace the label.

Parsing of prefixes is strict and case-sensitive, as SI is:

- `m` is milli, `M` is mega
- `k` is kilo
- `G` is giga
- `mm` is millimetre, `Mm` is megametre

Unknown prefixes and unknown unit names are errors. The allowed prefix list and the built-in unit list are **TBD** beyond the SI prefixes and the units named above. Temperature offsets (Celsius) are **TBD**; a first version can support kelvin only and say so.

Glint does not try to be a full units system with every named derived unit in science. It knows dimensions, scale, and a short list of names. More names can be added later without changing the representation.

## 6. Plots

### 6.1 First plot type

The first plot is XY: line, scatter, or both. It must support Igor-style overlays:

- Dozens of traces on one plot.
- Move a trace to another axis.
- Per-trace x and y scale, and per-trace x and y offset.

The owner said that in Igor it is easy to plot dozens of waves on the same plot, move traces to the other axis, scale them, and add offsets. He wants that.

### 6.2 Axes

Multiple axes. Each axis is fully configurable, at the level the owner described for Igor, which he called the gold standard:

- Axis label, font, font size, orientation, and distance from the axis.
- How numbers are drawn, and the number format.
- How ticks are drawn: thickness, inside, outside, or crossing.
- Minor ticks on or off.
- Tick count, including an automatic mode.
- Axis color.
- Mirror the axis on the opposite side.
- Grid on or off.
- Auto ticks that tighten as the user zooms in, so there are still references.

The first XY milestone needs pan, zoom, and readable automatic ticks. The full axis dialog can come later, but the axis model should already store these settings so the dialog is not a rewrite.

### 6.3 Hover, markers, legends

- Hover readout and markers. The owner noted these already exist in the current plotting he uses, and asked for them for completeness.
- Legends are movable. The owner wants to grab a corner and drag the legend anywhere.
- Double-click the body of the legend to configure it: which traces appear, what the trace symbol looks like, what the legend marker looks like.
- **Compound legends:** color represents one table column, marker represents another. The owner coined that name for a JMP feature he found very useful.

### 6.4 Drawing layer

A later milestone adds an annotation layer: lines, arrows, boxes, and text. The owner called Igor the gold standard here.

Each object is anchored in one of three coordinate systems:

- **Axis coordinates:** x and y values on named axes. This is the convenient one. An object tied to the left and right axes stays in the right place under pan and zoom.
- **Relative coordinates:** fractions of the plot or the page.
- **Absolute coordinates:** fixed positions.

The drawn objects should look clean. Exact default styles are **TBD**.

### 6.5 Later plot types

After the XY path is solid: complex plots, Smith charts, polar plots, box plots, histograms, 2-D images, contours, heat maps, and a scatter-plot matrix (every column versus every other column). The owner listed these. Order among them is **TBD**.

### 6.6 QCanvasPainter limits that affect plot look

Qt's documentation for QCanvasPainter in 6.12 states, among other limits:

- Strokes are solid. Dashed and dotted lines are not supported by the painter.
- Clipping is rectangular. Clipping to an arbitrary path is not supported.
- There is no CPU (software) backend. Drawing goes through the GPU.

Publication plots often use dashed traces. Glint will need its own dashed-line drawing (short segments along the path) unless Qt adds dashes later. That work belongs with the first serious XY styling, and it needs a visual check.

A machine with no usable GPU is a real constraint. Fallback behavior is **TBD**. See open questions.

## 7. Interactivity

JMP-style interaction, as the owner described it:

- Lasso select and box select on a plot.
- Legend selection: click a legend item; unselected traces mute; if a table is open, the matching rows highlight.
- Linked brushing: a selection in one plot appears in every other open plot of the same data, and in the table.
- A data-table viewer and editor. The owner said Igor's table can inspect and change data, but is not as polished as JMP's, and that selecting rows in the table and seeing them in the plots is very convenient. He is not sure how far to take the JMP table analogy. The first table milestone is: view the data, select rows, edit a cell, and see selection linked to plots. A richer table (formulas, column roles, and so on) is **TBD**.

Pan and zoom should feel like the easy pan and zoom the owner already likes. The exact mouse bindings are **TBD**.

## 8. Linked views, in one picture

```
        Table rows  (selected, hidden, excluded, marker, color)
              ^
              |
     shared Selection
              ^
     +--------+--------+
     |        |        |
   Plot A   Plot B   Legend / table view
```

Any view can change the selection. All views read it. No view keeps a private copy that can drift.

## 9. Real-time data

The owner wants real-time plotting, as in DAQ-style acquisition, with high-speed ring buffers and other containers.

A **ring buffer** is a fixed-size array used as a loop. New samples overwrite the oldest ones when the buffer is full. The acquisition thread writes; the plot thread reads the newest window. Neither waits on the other for ordinary appends.

Plan:

- Single producer, single consumer, lock-free for the common DAQ case. "Lock-free" means the writer does not take a mutex that the reader might hold. The reader may see a slightly older sample; it must never see a half-written sample.
- The buffer stores raw samples. Decimation for the live window is done on the read side.
- Overflow policy (drop oldest, or count drops and keep going) is **TBD**. The live-append budget in section 3 assumes the producer is not blocked.

This milestone comes after a static XY plot can already pan and zoom inside the frame budget. A live plot that cannot pan quickly is not useful.

## 10. Rendering and publication export

### 10.1 Screen

The screen path uses QCanvasPainter, through `QCanvasPainterWidget` unless a later review picks another Qt host. QCanvasPainter is Qt's GPU 2-D painter. It was a technology preview in Qt 6.11. Qt 6.12, released 30 September 2026 as a long-term-support release, moved the core Canvas Painter API out of technology preview. The owner asked for QCanvasPainter specifically, and he likes the look of the plots he already has that use it.

Qt 6.12 is the planned floor because that is the first release where this API is supported rather than preview. Whether any older Qt is allowed is **TBD**.

### 10.2 Publication files

The owner agreed that publication quality likely needs a parallel path. QCanvasPainter draws to the GPU. A journal PDF or an SVG needs vector output: lines and text that stay sharp when the page is scaled, not a screenshot.

So Glint has two backends:

1. Screen: QCanvasPainter.
2. Export: PDF and SVG.

They must produce the same look: same layout, same ticks, same fonts as far as the formats allow, same trace order, same annotations.

### 10.3 How the two paths share layout

Do not write the plot twice.

Shared code, with no GPU and no PDF calls:

- Axis ranges, tick positions, and tick labels.
- Trace geometry after scale, offset, and decimation.
- Legend contents and placement.
- Annotation positions, resolved from axis, relative, or absolute coordinates into a common page space.

That shared result is a **display list**: a plain list of drawing commands ("stroke this polyline", "fill this text at this point"). A display list is not a picture. It is the recipe.

Each backend walks the same display list:

- The screen backend turns commands into QCanvasPainter calls.
- The export backend turns the same commands into PDF or SVG.

Layout tests can run without a window: build the display list and check tick positions and geometry. Pixel comparisons of the two backends come later, with a stated tolerance, because GPU antialiasing and PDF rasterizers will not match bit for bit.

Dashed lines, if Glint draws them as segments, are expanded in the shared path so both backends dash the same way.

## 11. Interop

### 11.1 C++ inside, C at the boundary

Inside the library, the API is C++.

At the boundary, a shared library exposes a stable plain C API. The owner put it simply: everything can speak C.

Rules for that C API:

- Opaque handles. A handle is a pointer the caller stores and passes back. The caller never sees the C++ object layout.
- No C++ types across the boundary. No `std::string`, no references, no exceptions. Errors come back as status codes, with a function that returns a message.
- The library owns memory it returns, unless the API says the caller must free it, and then it provides the matching free function.
- The ABI (the binary shape of the API) changes only with a documented version bump. Adding a function is allowed. Changing an existing function is not.

Julia calls this with `ccall`. Python calls it with `ctypes` or `cffi`. Other languages do the same.

A thin Julia package and a thin Python package can come later. They are wrappers, not a second implementation.

### 11.2 Viewer and live connection

The standalone viewer opens:

- An HDF5 experiment file.
- A live local connection from another process, for example Julia. The transport (local socket, shared memory, or something else) is **TBD**.

The viewer is a tool on top of the library. It is not the only way to use Glint. A C++ or Julia program can embed the plot widget or call the C API directly. Whether the first C API can create a window, or only the data model, is **TBD**. The milestone plan below exposes data first, then plotting.

### 11.3 HDF5 experiment files

The owner likes that Igor can pack an experiment into one HDF5 file: data, plots, code, reports. He wants that capability. Code can live in Julia; the compiled Glint tool plots, either by a direct call or by opening the file.

A Glint experiment file holds:

- Waves and tables.
- Plots, including full styling (axes, traces, legends, annotations).
- Notes.
- Optionally, code or a path to code. Whether Glint stores Julia source inside the file, or only a reference, is **TBD**.

HDF5 is a widely used scientific file format. Its license is BSD-style and can be used from an MIT project if the notice is kept.

The on-disk schema needs a version number from the first file Glint writes. Stability policy (what may change before 1.0) is **TBD**.

## 12. Repository structure

Proposed layout, filled in as milestones land:

```
DESIGN.md
AGENTS.md
LICENSE
README.md
CMakeLists.txt
include/glint/          public C++ headers, later
include/glint_c/        public C headers, later
src/core/               waves, units, tables, selection
src/plot/               layout, display list, axes
src/render_qpainter/    QCanvasPainter backend   (name TBD)
src/export/             PDF and SVG
src/capi/               C API
apps/viewer/
apps/table/             if the table is a separate tool
bench/
tests/
```

The first PR after this design, if the owner approves, should still be small. The tree above is the destination, not a demand to create empty folders now.

This planning PR adds only a placeholder library and one trivial test, so CI has something to build. That placeholder is not the start of the plotting library.

## 13. License and independent development

Glint source is MIT. Copyright (c) 2027 Numeric Solutions LLC.

The owner decided: develop independently, and keep the MIT license. MIT is important to him.

Consequences that follow from public license texts, not from legal advice:

- Most Qt modules are available under LGPL-3.0. LGPL allows use from an MIT or proprietary program if the Qt libraries stay replaceable (in practice, dynamic linking) and the LGPL notices are shipped.
- Qt Canvas Painter is not in that group. Qt's 6.12 licensing page lists Qt Canvas Painter among modules available under GNU GPL version 3, not LGPL. The Canvas Painter documentation says the runtime is commercial or GPL-3.0. The source headers say `LicenseRef-Qt-Commercial OR GPL-3.0-only`.
- MIT code can be combined with GPL code. The combined program that is distributed, if it links GPL Canvas Painter, has to satisfy GPL-3.0 for that combination. A user who wants to keep their own program closed-source would need a commercial Qt license for Canvas Painter.
- HDF5's BSD-style license is compatible with MIT, with the usual notice.

This is the main license issue in the project. It is listed again under open questions. No GUI code should land until the owner decides how Glint will ship Canvas Painter.

NanoVNA-Saver and nanovna-saver-cpp are GPL. Glint does not copy or port their code. The owner's wish is an independent MIT toolkit.

## 14. Milestone plan

Small PRs, one at a time. Each PR that adds behavior adds tests. Each PR that can affect a speed budget adds or updates a benchmark.

The order below starts from the owner's list and adjusts it for three reasons: the data model has to exist before plots; decimation has to exist before anyone can claim the XY plot is fast; the C API is easier to keep stable if it first wraps a core that already has tests.

| Step | PR | Why this order |
| --- | --- | --- |
| 0 | This planning PR: design, license, agent rules, placeholder CI. | Owner review before library code. |
| 1 | Core Wave, including `[i]`, `(x)`, uniform scaling, paired x, cached statistics. No GUI. Tests and benchmarks. | Everything else stores waves. |
| 2 | Units: dimension vector, scale, strict prefix parse, axis label helper. Tests. | Axis labels and wave metadata need this before plots. Small enough to be its own PR. |
| 3 | Table and Selection, including row state. No GUI. Tests. | Linked interaction depends on this. Doing it after plots would force a rewrite of selection. |
| 4 | Min/max decimation and cached levels. No GUI. Tests that the min/max envelope matches the raw data, and benchmarks on large waves. | Speed is the top requirement. The XY plot must not be written against a "draw every point always" path that later has to be torn out. |
| 5 | XY chart: axes, pan, zoom, overlays, scale and offset, decimation on screen. Speed benchmarks against section 3. | First visible plot. Needs steps 1–4. |
| 6 | C API for the core, then for the XY plot. One Julia example that plots through `ccall`. | Julia is the primary caller. The example uses explicit `return`. |
| 7 | HDF5 experiment files, then the viewer app that opens them. | A file the viewer can open is more useful than an empty viewer. |
| 8 | Table view and linked selection across plot, legend, and table. | Needs selection (step 3) and a plot (step 5). |
| 9 | Movable, configurable legends, including compound legends. Axis dialog. | Interaction and publication styling, after the plot already works. |
| 10 | Drawing layer with axis, relative, and absolute anchors. | Needs stable axis coordinates from step 5. |
| 11 | Vector export, PDF and SVG, sharing the display list. | Needs the display list from the XY work. Doing export earlier would freeze a layout that is still moving. |
| 12 | More plot types. | After XY, export, and selection, so new plot types inherit them. |
| 13 | Real-time ring buffers and live plotting. | After the static plot already meets the frame budget. |

Adjustments from the owner's first list:

- Units are split from Wave so each PR stays reviewable.
- Decimation is its own step, before the chart, because "never draw more than the screen can resolve" is a requirement of the first plot, not a later optimization.
- The C API comes after the XY chart, with a Julia example, matching the owner's list. A data-only C API could come earlier; that is **TBD** if he wants Julia to read waves before any plot exists.
- Real-time buffers stay late, as he listed, because they need a plot that is already fast.

Live connection from Julia to the viewer can ride with step 7 or wait until after the file-based viewer works. **TBD**.

## 15. Testing and CI

Already required, starting with this planning PR:

- Linux CI.
- GCC and Clang, Release, `-Werror`.
- A separate job with AddressSanitizer and UndefinedBehaviorSanitizer, leak detection on (`detect_leaks=1`).

When the library exists:

- Unit tests for waves, units, tables, selection, decimation, and layout.
- Benchmarks for the budgets in section 3.
- Later, a small set of image checks for plot look. GPU images vary by driver; those checks need a tolerance and a named reference machine. **TBD**.

CI does not yet install Qt. The placeholder does not need it. The first GUI PR adds Qt 6.12 to CI.

## 16. Open questions for the owner

Please mark each of these. Until then they stay **TBD**.

1. **Qt Canvas Painter license.** Canvas Painter is GPL-3.0 or commercial, not LGPL. Glint source can stay MIT, but a distributed Glint program that links Canvas Painter is a GPL combination unless the Qt commercial license is used. Is that acceptable for an MIT project whose users may include closed-source labs and products? Options include: accept GPL for the GUI tools; require a commercial Qt license for those users; or keep a non-GPL renderer as well. This should be decided before GUI code.

2. **Qt version floor.** Plan is Qt 6.12 only, because Canvas Painter left technology preview there. Is 6.12 the hard floor?

3. **No GPU, and missing painter features.** QCanvasPainter has no software backend, and it does not draw dashed lines. What should Glint do on a machine with no usable GPU? Is drawing dashes ourselves acceptable for publication plots?

4. **QCanvasPainterWidget versus Qt Quick.** The plan uses the widget class, which matches a desktop viewer. Is that the right host?

5. **Python priority.** Julia is primary. When should Python bindings land, and are `ctypes`/`cffi` on the C API enough for the first Python users?

6. **HDF5 schema stability.** May the experiment file format change until Glint 1.0, as long as the file stores a version number? Should Julia code be stored inside the file, or only beside it?

7. **Scripting inside the viewer.** Should the viewer run code, or only display files and live data, with Julia remaining the place where code is written?

8. **Other dependency licenses.** Qt Core, Gui, and Widgets are LGPL or commercial. LGPL use from MIT code is a known pattern, with dynamic-linking and notice duties. HDF5 is BSD-style. Are there other libraries you already want in or out (for example a PDF library)?

9. **Windows and macOS.** Plan is Linux first. Do you want either of the others before the first viewer, or only after Linux is solid?

10. **Markers and colors.** Do you accept the recommendation in section 4.4: per-row marker and color on the table, per-trace defaults on the trace?

11. **Excluded rows.** When a row is excluded, should plots still draw it, and how?

12. **Speed budgets and reference machine.** Are the proposed limits in section 3 acceptable as starting requirements? Which machine should CI treat as the reference?

13. **Scatter decimation.** For scatter plots with more points than pixels, is a density view acceptable when zoomed out, if zooming in returns to drawing every point?

14. **Table tool.** Separate app, or a window of the viewer?

15. **C API and windows.** Should the first C API be data-only, with plotting added after the XY chart, or must Julia be able to open a plot window in the first C API PR?

16. **Element types.** Is `double` enough for the first wave type?

17. **Live connection.** Preferred transport from Julia to the viewer: local socket, shared memory, or no preference?

## 17. Terms used in this document

| Term | Meaning |
| --- | --- |
| ABI | The binary shape of a library interface: which functions exist and how arguments are passed. Callers break if it changes carelessly. |
| API | The functions a programmer calls. |
| Benchmark | A timed test with a pass/fail limit. |
| CI | Continuous integration: GitHub builds and tests each pull request. |
| Decimation | Drawing fewer marks than there are samples, without changing what the screen shows. |
| Display list | A list of drawing commands produced by layout, consumed by a renderer. |
| GPU | The graphics processor. QCanvasPainter draws there. |
| GPL / LGPL / MIT | Software licenses. MIT is permissive. LGPL allows linking under conditions. GPL requires the combined distributed program to follow GPL. |
| HDF5 | A file format for scientific data, with groups and datasets inside one file. |
| Lock-free | Threads coordinate without a mutex, so one thread cannot stall the other by holding a lock. |
| Ring buffer | A fixed array used in a loop for streaming samples. |
| Wave | Igor's name for a data array, used here for the same idea. |

## 18. Sources

Owner's notes and follow-up, as provided for this design. Qt 6.12 Canvas Painter documentation and Qt 6.12 licensing page, for the painter limits and the GPL listing. HDF5 license text from The HDF Group, for the BSD-style license note.

No performance figures in this document are taken from Igor Pro, JMP, or Makie.
