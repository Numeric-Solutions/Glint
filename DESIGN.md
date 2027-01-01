# Glint design

Status: design stage. This document is for the owner to review before any library code is written. Items marked **TBD** are not decided.

Glint is a planned open-source toolkit for interactive, publication-quality plots. The source is MIT-licensed. The implementation language is C++20. The planned screen path is Glint's own drawing layer on NanoVG, hosted in a Qt 6.12 Widgets window on Linux first. Julia and Python are equally primary. Other languages reach Glint through a plain C API.

This design is based on the owner's notes and on decisions made with him, including his answers of 1 January 2027 to the first list of open questions. It does not invent performance numbers for Igor Pro, JMP, Makie, NanoVG, or any other existing tool. Where those tools are mentioned, the wording follows the owner's own experience, or a cited public source.

## 1. Goal

The goal is to restore flow state in data work.

About ten years ago the owner used SAS JMP, Igor Pro, and Excel. Excel was for looking at tables and moving things around. Igor Pro was for signals and images: publication-quality plots, and "crazy fast." JMP was for statistics, and for when he did not yet know what he was looking at. He could plot everything versus everything, lasso a clump of points, and see that selection in every open plot and in the data table. He misses that.

He has been using Makie from Julia. In his words it is "just Okay." The plots do not look as good as Igor. It is "crazy slow, especially the first time you launch it." The interactivity of GLMakie "leaves a lot to be desired." He finds CairoMakie nicer-looking than GLMakie. When he really needs to inspect data or overlay plots, he still exports Julia vectors and jumps into Igor.

He also likes the plots in nanovna-saver-cpp. He called them the best he has seen, and the first time he liked a plot better than Igor Pro. Glint may aim at that kind of look. Glint is developed independently and must never copy or port code from NanoVNA-Saver or nanovna-saver-cpp, which are GPL.

The toolkit should combine:

- Igor Pro's publication-quality, fast plotting of signals and images, and Igor's waves. Arbitrary Igor-style plots are the priority.
- JMP's linked interactive exploration: select in a plot, a legend, or a table, and see the selection everywhere.

It should be usable from C++, from Julia, from Python, and from real-time data acquisition. Julia and Python are equally primary, so the project can attract contributors from both.

Speed is the top requirement. The owner was direct: startup must be fast, and using the tools must feel fast. "You can't get into a good flow-state with slow tools."

## 2. What Glint is

Glint is a library plus a few small tools, not a single giant application. Start small and expand. If the work is good enough, it may attract contributors.

Planned pieces:

| Piece | Role |
| --- | --- |
| Core library | Waves, units, tables, selection, later plots. No window required for the data model. |
| Screen renderer | Glint's own drawing layer on NanoVG, on the GPU. |
| Export | PNG, JPEG, GIF, PDF, SVG, and other formats, with the same look as the screen. |
| C API | A shared library with a stable plain C interface. The first C API is data-only. |
| Viewer app | Opens plots from HDF5 experiment files, or from a live local connection. The data table is a window inside the viewer. |

Code stays in the user's language. Glint plots. The owner wants either a direct call from Julia or Python, or an HDF5 file that a compiled Glint tool opens.

How waves and tables fit together is not fully settled. See section 17, concept A. Arbitrary Igor-style plots of waves are the priority.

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

Scatter plots are different. Two points can share a column and still both need to be seen, if they are far apart in y and the marker matters. The owner accepted a density view for scatter when zoomed out. Zooming in returns to drawing every point. The exact density rule, and the point count at which it starts, are **TBD**. That rule needs a visual test, not only a speed test.

Cached levels: for a long wave, also store min/max summaries at coarser steps (for example every 2, 4, 8, ... samples). Zoomed out, the renderer reads a coarse level. Zoomed in, it reads a finer level or the raw samples. Building those summaries is a one-time or incremental cost, not a per-frame cost.

### 3.3 Proposed budgets

These numbers are proposals. The owner named the reference machine. He did not separately confirm each number. They are not measurements of Glint, and they are not measurements of Igor, JMP, or Makie. Glint does not exist yet.

A **benchmark** is a small program that times one operation and fails if the time is over the budget.

Reference machine for absolute budgets: the owner's XPS desktop, i9-14900K, RTX 4070, Linux Mint. Absolute budgets run there as a self-hosted runner, only on manual trigger or on trusted branches, never on fork pull requests.

GitHub-hosted CI cannot use that machine, and it has no GPU budget to enforce. For non-GPU work, GitHub-hosted CI runs relative regression checks: compare the timing with the base commit, and fail when the new code is noticeably slower. The exact "noticeably slower" threshold is **TBD**.

| Budget | Proposed limit | How it is measured |
| --- | --- | --- |
| Cold start to first plot | 300 ms | Start the viewer process with a small saved plot (about 1 000 points, one trace). Stop the clock when the first frame that contains the plot has been presented. "Cold" means the process was not already running. OS file cache may be warm; the benchmark records that. |
| Warm interaction frame | 8 ms of Glint work, and the frame still presented within 16.7 ms | Pan or zoom a plot of 8 traces × 1 000 000 points on a 1920×1080 plot area. Time the data prep plus draw submission. 16.7 ms is one frame at 60 Hz. |
| Same, heavier overlay | 16 ms of Glint work | 24 traces × 1 000 000 points, same area, pan and zoom. |
| Hover | 4 ms | Move the pointer; find the nearest point or trace and update the readout. |
| Linked selection | 16 ms | Lasso about 10 000 points; update selection and refresh every open view of that data (two plots and one table, in the benchmark). |
| Live append | 1 000 000 samples/s sustained into the ring buffer, plot still interactive | A producer thread appends; the plot shows the latest window. Count dropped samples. The budget is zero drops at that rate on the reference machine. |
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

Arbitrary Igor-style plots of waves are the priority. A plot of waves must not require a table. How tables sit beside waves is concept A in section 17.

### 4.1 Wave

A **wave** is Igor's name for the standard array. Glint uses the same word.

A wave holds:

- A 1-D or 2-D array of numbers. The first element type is IEEE 64-bit float (`double`). Other normal C and C++ numeric types, including integers, come later.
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

Waves of different lengths can share an x-scaling range. In Igor, a 10 000-point scan and a 50-point scan over the same distance overlay with no extra user work. Glint keeps that.

### 4.2 Table

A **table**, in the JMP sense, is a set of columns of equal length. Each column is a wave. Rows line up: row `i` is index `i` in every column. That is what row-based linked selection needs.

Each row has state, stored on the table, not copied into every plot:

- selected
- hidden
- excluded
- marker
- color

The owner chose JMP's meaning, and the two flags are independent:

- **Excluded** removes the row from statistics and calculations.
- **Hidden** removes the row from plots.
- A row can be excluded, hidden, both, or neither.

A wave can exist without a table. Whether a table is only this equal-length group, or also an Igor-style side-by-side view of unequal-length waves, is concept A in section 17.

### 4.3 Selection

There is one shared **selection** model.

For data that live in an equal-length table, a selection is a set of rows. Selecting in any plot, legend, or table updates that shared model. Every other open view of the same data highlights the selected rows and mutes the rest. The owner described this as insanely powerful, and as the thing that let him understand confusing data quickly.

Mute means the unselected points stay visible but quieter (lower opacity or a gray). The exact mute style is **TBD**.

Selection can be replaced, added to, or subtracted from. The modifier keys are **TBD**.

A second kind of link, by x-range, is a proposal in concept A. It is not decided.

### 4.4 Where markers and colors live

The owner accepted this rule.

Per-row marker, color, hidden, and excluded live on the table row, as JMP does. Per-trace style (the color and marker used when a row has no override) lives on the trace.

Why:

- The owner's use case is several plots of the same data. If the marker lived on one trace, the other plots would not see it.
- Linked selection already needs row identity on the table. Marker and color are the same kind of per-row fact.
- Igor-style overlays still work: a trace can have its own default color, line, and marker. A row override wins only when that row sets one.

A plot that is not tied to a table (a single wave, Igor-style) uses the trace style only.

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

How units cross the C API is concept D in section 17.

## 6. Plots

### 6.1 First plot type

The first plot is XY: line, scatter, or both. Arbitrary Igor-style plots of waves are the priority. The first XY plot must support Igor-style overlays:

- Dozens of traces on one plot.
- Move a trace to another axis.
- Per-trace x and y scale, and per-trace x and y offset.
- Waves of different lengths on the same x range, with no extra user work.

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

The owner noted that movable, configurable legends and other custom features favor owning the drawing layer.

### 6.4 Drawing layer

A later milestone adds an annotation layer: lines, arrows, boxes, and text. The owner called Igor the gold standard here.

Each object is anchored in one of three coordinate systems:

- **Axis coordinates:** x and y values on named axes. This is the convenient one. An object tied to the left and right axes stays in the right place under pan and zoom.
- **Relative coordinates:** fractions of the plot or the page.
- **Absolute coordinates:** fixed positions.

The drawn objects should look clean. Exact default styles are **TBD**.

### 6.5 Later plot types

After the XY path is solid: complex plots, Smith charts, polar plots, box plots, histograms, 2-D images, contours, heat maps, and a scatter-plot matrix (every column versus every other column). The owner listed these. Order among them is **TBD**.

### 6.6 NanoVG limits that affect plot look

NanoVG is a small GPU vector drawing library. Its public header describes OpenGL backends, path fill and stroke, rectangular scissor clipping, and TrueType text through a glyph atlas.

Facts that matter for plots, from NanoVG's own header and from the author's public replies:

- Strokes in the public API are solid. The author has stated that NanoVG does not support drawing dashed lines. Publication plots often use dashed traces. Glint will draw dashes itself, as short segments along the path, unless a later review picks another method. That work belongs with the first serious XY styling, and it needs a visual check.
- Clipping in the public API is a scissor rectangle, which may be transformed. Clipping to an arbitrary path is not part of that API.
- Text fill in the public API is a solid color. The header documents font size, letter spacing, alignment, and a blur used for simple effects. It does not document complex text shaping.
- NanoVG's usual backends draw with OpenGL. There is no software fallback in this plan. The owner accepted GPU-only drawing.

Which NanoVG sources Glint vendors (the original project, a maintained fork, or a copy Glint maintains) is **TBD**.

A machine with no usable GPU will not run the screen path. That is accepted.

## 7. Interactivity

JMP-style interaction, as the owner described it:

- Lasso select and box select on a plot.
- Legend selection: click a legend item; unselected traces mute; if a table is open, the matching rows highlight.
- Linked brushing: a selection in one plot appears in every other open plot of the same data, and in the table.
- A data-table viewer and editor, as a window inside the viewer, so plot and table stay tightly integrated. The owner said Igor's table can inspect and change data, but is not as polished as JMP's, and that selecting rows in the table and seeing them in the plots is very convenient. The first table milestone is: view the data, select rows, edit a cell, and see selection linked to plots. A richer table (formulas, column roles, and so on) is **TBD**.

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
   Plot A   Plot B   Legend / table window
```

Any view can change the selection. All views read it. No view keeps a private copy that can drift.

This picture is the JMP-style row link. Concept A may add a second link by x-range, so waves of different lengths can still brush together.

## 9. Real-time data

The owner wants real-time plotting, as in DAQ-style acquisition, with high-speed ring buffers and other containers.

A **ring buffer** is a fixed-size array used as a loop. New samples overwrite the oldest ones when the buffer is full. The acquisition thread writes; the plot thread reads the newest window. Neither waits on the other for ordinary appends.

Plan:

- Single producer, single consumer, lock-free for the common DAQ case. "Lock-free" means the writer does not take a mutex that the reader might hold. The reader may see a slightly older sample; it must never see a half-written sample.
- The buffer stores raw samples. Decimation for the live window is done on the read side.
- Overflow policy (drop oldest, or count drops and keep going) is **TBD**. The live-append budget in section 3 assumes the producer is not blocked.

This milestone comes after a static XY plot can already pan and zoom inside the frame budget. A live plot that cannot pan quickly is not useful.

## 10. Rendering and export

### 10.1 Screen

Glint does not use Qt Canvas Painter. The owner decided to keep the whole project MIT, and to own the drawing layer. Movable legends and other custom features favor that anyway.

Plan:

- Glint has its own renderer interface: a small set of drawing calls that layout code uses. Layout does not call NanoVG, OpenGL, or Qt painting directly.
- The first GPU backend implements that interface with NanoVG.
- On Linux first, the NanoVG backend is hosted in a Qt Widgets OpenGL widget. Qt Quick is not the host.
- The interface exists so the GPU backend can be swapped later for macOS and Windows, for example a QRhi-based backend or a Metal backend. Which of those comes first is **TBD**.
- GPU drawing is required. There is no software fallback.

NanoVG's zlib license is compatible with an MIT project if the notice is kept and altered sources are marked as altered.

### 10.2 Text

Text quality is a design concern. NanoVG's built-in text loads TrueType fonts and draws glyphs from an atlas. That is enough for simple labels. It is a weak base for publication text: the public API does not document shaping for complex scripts, and glyph placement is the library's own.

Glint should consider shaping text with Qt or FreeType, then drawing the resulting glyphs. Which of those, and whether axis numbers and annotations share one text path, is **TBD**. The choice must work on the export path too, so a tick label on screen and the same label in a PDF use the same shaped glyphs as far as the formats allow.

### 10.3 Export files

The owner wants export to many formats: PNG, JPEG, GIF, PDF, SVG, and others.

Raster formats (PNG, JPEG, GIF) can be a picture of the plot. PDF and SVG need vector output: lines and text that stay sharp when the page is scaled, not a screenshot.

Screen and export must produce the same look: same layout, same ticks, same fonts as far as the formats allow, same trace order, same annotations.

Which libraries write PDF, SVG, and the raster files is **TBD**. Each one needs a license check before it is added.

### 10.4 How the paths share layout

Do not write the plot twice.

Shared code, with no GPU and no file-format calls:

- Axis ranges, tick positions, and tick labels.
- Trace geometry after scale, offset, and decimation.
- Legend contents and placement.
- Annotation positions, resolved from axis, relative, or absolute coordinates into a common page space.

That shared result is a **display list**: a plain list of drawing commands ("stroke this polyline", "fill this text at this point"). A display list is not a picture. It is the recipe.

Each backend walks the same display list:

- The screen backend turns commands into calls on Glint's renderer interface, which the NanoVG backend draws.
- The export backends turn the same commands into PDF, SVG, or a raster image.

Layout tests can run without a window: build the display list and check tick positions and geometry. Pixel comparisons of screen and export come later, with a stated tolerance, because GPU antialiasing and file rasterizers will not match bit for bit.

Dashed lines are expanded in the shared path so every backend dashes the same way.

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

The first C API is data-only: waves, units, tables, and selection. It does not open a window. Plotting through the C API comes after the XY chart exists.

A thin Julia package and a thin Python package are wrappers, not a second implementation. Both languages are equally primary.

### 11.2 Viewer and live connection

The standalone viewer opens:

- An HDF5 experiment file.
- A live local connection from another process, for example Julia or Python.

Live transport, chosen for generality and robustness:

- A local socket: a Unix domain socket on Linux, and a named pipe on Windows later.
- A simple versioned message protocol, usable from Julia, Python, and C/C++.
- Shared memory for large arrays is a later speed path, behind the same protocol. Callers should not need a second API to get the faster path.

The exact message layout is **TBD**. The protocol version is part of the first live connection.

The viewer is a tool on top of the library. It is not the only way to use Glint. A C++ program can use the C++ API. Julia and Python start with the data-only C API.

### 11.3 HDF5 experiment files

The owner likes that Igor can pack an experiment into one HDF5 file: data, plots, code, reports. He wants that capability. Code can live in Julia or Python; the compiled Glint tool plots, either by a direct call or by opening the file.

HDF5 is the primary file format to start. Other formats are planned for the long term. See concept E.

A Glint experiment file holds:

- Waves and tables.
- Plots, including full styling (axes, traces, legends, annotations).
- Notes.
- Optionally, code or a path to code. How code is stored is part of concept B, and is **TBD**.

HDF5 is a widely used scientific file format. Its license is BSD-style and can be used from an MIT project if the notice is kept.

The on-disk schema has a version number from the first file Glint writes. The format may change before 1.0. Readers use the version number to know what they are looking at.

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
src/render/             renderer interface
src/render_nanovg/      NanoVG backend
src/export/             PNG, JPEG, GIF, PDF, SVG, and others
src/capi/               C API
apps/viewer/            viewer, including the table window
bench/
tests/
```

The first PR after this design, if the owner approves, should still be small. The tree above is the destination, not a demand to create empty folders now.

This planning PR adds only a placeholder library and one trivial test, so CI has something to build. That placeholder is not the start of the plotting library.

Core code uses portable C++ and standard library facilities. Linux-only APIs do not belong in the core. Platform specifics, including Unix domain sockets versus named pipes, sit behind interfaces.

## 13. License and independent development

Glint source is MIT. Copyright (c) 2027 Numeric Solutions LLC.

The owner decided: develop independently, and keep the MIT license. MIT is important to him. He also decided not to use Qt Canvas Painter, so the project does not take on that module's GPL terms.

Consequences that follow from public license texts, not from legal advice:

- Qt Core, Gui, and Widgets are available under LGPL-3.0 or a commercial Qt license. LGPL allows use from an MIT or proprietary program if the Qt libraries stay replaceable (in practice, dynamic linking) and the LGPL notices are shipped.
- NanoVG is zlib-licensed. That license is permissive. Keep the notice. Mark altered NanoVG sources as altered.
- HDF5's BSD-style license is compatible with MIT, with the usual notice.
- Qt Canvas Painter is GPL-3.0 or commercial. Glint does not use it.

NanoVNA-Saver and nanovna-saver-cpp are GPL. Glint does not copy or port their code. The owner's wish is an independent MIT toolkit.

## 14. Milestone plan

Small PRs, one at a time. Each PR that adds behavior adds tests. Each PR that can affect a speed budget adds or updates a benchmark.

The order below starts from the owner's list and adjusts it for these reasons: the data model has to exist before plots; decimation has to exist before anyone can claim the XY plot is fast; the first C API is data-only, so it can land before any window exists; Julia and Python both get an example when that C API lands.

| Step | PR | Why this order |
| --- | --- | --- |
| 0 | This planning PR: design, license, agent rules, placeholder CI. | Owner review before library code. |
| 1 | Core Wave, including `[i]`, `(x)`, uniform scaling, paired x, cached statistics. `double` only. No GUI. Tests and benchmarks. | Everything else stores waves. |
| 2 | Units: dimension vector, scale, strict prefix parse, axis label helper. Tests. | Axis labels and wave metadata need this before plots. Small enough to be its own PR. |
| 3 | Table and Selection, including row state. No GUI. Tests. | Linked interaction depends on this. Concept A may refine the table, so this PR stays close to the accepted row-state rules and does not invent a second table model. |
| 4 | Data-only C API for waves, units, tables, and selection. One Julia example and one Python example. | The owner wants the first C API data-only. Both languages are primary. The Julia example uses explicit `return`. |
| 5 | Min/max decimation and cached levels. No GUI. Tests that the min/max envelope matches the raw data, and benchmarks on large waves. | Speed is the top requirement. The XY plot must not be written against a "draw every point always" path that later has to be torn out. |
| 6 | XY chart: axes, pan, zoom, overlays, scale and offset, decimation on screen, NanoVG behind the renderer interface. Speed benchmarks against section 3. | First visible plot. Needs steps 1–5. Arbitrary wave overlays are the priority. |
| 7 | HDF5 experiment files, then the viewer app that opens them. | A file the viewer can open is more useful than an empty viewer. |
| 8 | Table window inside the viewer, and linked selection across plot, legend, and table. | Needs selection (step 3) and a plot (step 6). The table is not a separate app. |
| 9 | Movable, configurable legends, including compound legends. Axis dialog. | Interaction and publication styling, after the plot already works. |
| 10 | Drawing layer with axis, relative, and absolute anchors. | Needs stable axis coordinates from step 6. |
| 11 | Export: PDF and SVG first, then PNG, JPEG, GIF, and other formats, sharing the display list. | Needs the display list from the XY work. Doing export earlier would freeze a layout that is still moving. |
| 12 | C API for plotting, once the XY chart is stable. | The first C API stays data-only. |
| 13 | More plot types. | After XY, export, and selection, so new plot types inherit them. |
| 14 | Real-time ring buffers and live plotting. Live local socket can start with the viewer, or wait until this step. **TBD**. | After the static plot already meets the frame budget. |

Adjustments from the earlier plan:

- Units stay split from Wave so each PR stays reviewable.
- Decimation stays its own step, before the chart.
- The data-only C API moves before the chart, because the owner decided the first C API does not open a window.
- Python examples land with the Julia examples, because both languages are primary.
- The table is a viewer window, not `apps/table/`.
- Export covers more than PDF and SVG.
- Real-time buffers stay late, because they need a plot that is already fast.

## 15. Testing and CI

Already required, starting with this planning PR:

- Linux CI.
- GCC and Clang, Release, `-Werror`.
- A separate job with AddressSanitizer and UndefinedBehaviorSanitizer, leak detection on (`detect_leaks=1`).

When the library exists:

- Unit tests for waves, units, tables, selection, decimation, and layout.
- Relative regression benchmarks on GitHub-hosted CI for non-GPU work.
- Absolute speed budgets on the owner's XPS desktop, self-hosted, manual trigger or trusted branches only, never fork pull requests.
- Later, a small set of image checks for plot look. GPU images vary by driver; those checks need a tolerance. They belong on the reference machine. **TBD**.

CI does not yet install Qt or NanoVG. The placeholder does not need them. The first GUI PR adds Qt 6.12 to CI.

## 16. Owner decisions

Answers of 1 January 2027. Each item is resolved unless a leftover detail is marked **TBD**.

1. **Renderer license. Resolved.** Do not use Qt Canvas Painter. Build Glint's own drawing layer on NanoVG (zlib). Keep the whole project MIT. NanoVG sits behind Glint's renderer interface. Linux first: Qt Widgets OpenGL widget. See section 10.

2. **Qt version floor. Resolved for now.** Qt 6.12 is acceptable as the floor. Dropping Canvas Painter means the floor is no longer forced by the renderer. Lowering it later, to help contributors on distribution Qt, is **TBD**.

3. **GPU-only. Resolved.** No software fallback.

4. **Host. Resolved.** Qt Widgets, not Qt Quick.

5. **Python priority. Resolved.** Julia and Python are equally primary.

6. **HDF5. Resolved.** HDF5 is the primary file format to start. Other formats are a long-term plan. The format may change before 1.0. Every file stores a version number.

7. **Scripting. Moved.** Still under discussion. See concept B. Direction: no new language.

8. **Export formats. Resolved.** PNG, JPEG, GIF, PDF, SVG, and others. Which libraries write them is **TBD**.

9. **Windows and macOS. Resolved.** Linux first. macOS and Windows after Linux is in an OK state. Every decision must keep porting easy.

10. **Markers and colors. Resolved.** Section 4.4 is accepted.

11. **Excluded and hidden. Resolved.** JMP meaning. Excluded removes rows from statistics and calculations. Hidden removes them from plots. The two flags are independent.

12. **Reference machine. Resolved.** The owner's XPS desktop (i9-14900K, RTX 4070, Linux Mint) is the reference for absolute speed budgets. Self-hosted runner, manual trigger or trusted branches only, never fork PRs. GitHub-hosted CI runs relative regression checks for non-GPU work. The proposed numbers in section 3.3 still need a yes or a change. The relative-regression threshold is **TBD**.

13. **Scatter density. Resolved.** A density view when zoomed out is accepted. The exact rule is **TBD**.

14. **Table tool. Resolved.** The table is a window inside the viewer. Waves versus tables stays open as concept A.

15. **First C API. Resolved.** Data-only.

16. **Element types. Resolved.** `double` first. Other normal C and C++ numeric types later.

17. **Live transport. Resolved.** Local socket (Unix domain socket; named pipe on Windows later) with a simple versioned message protocol. Shared memory for large arrays later, behind the same protocol. Message layout is **TBD**.

## 17. Concepts to settle early

This is a living list. These items should be discussed before the code that depends on them hardens.

### A. Waves versus tables

Igor's strength: waves of different lengths with the same x-scaling range overlay naturally, for example a 10 000-point scan and a 50-point scan over the same distance, with no user work. Arbitrary Igor-style plots are the priority.

JMP tables need equal-length columns and row-based linked selection.

**Proposal, for discussion:** waves are the primary objects. A table is a group or view of equal-length waves that carries JMP row states. Plots work on waves and never need a table. Linked selection is by row within a table, plus a second kind of link by x-range: brushing an x interval highlights the matching span in every wave with compatible x units, whatever its length. The table window can still display unequal-length waves side by side (Igor-style) where row states do not apply.

This proposal is not decided.

### B. Scripting model

No new language. Either BYOL (bring your own language), or, if the viewer runs code, a well-designed use of existing languages, for example Jupyter kernels, not a competing language. Compatible with Python, Julia, C/C++, and others.

Still to settle:

- BYOL only, or the viewer as a front end to existing language kernels (Jupyter protocol).
- Optional recording of GUI actions as code in the user's language, like Igor's command history.
- How code is stored in experiment files.

### C. Drawing layer on NanoVG

Settle, before the first XY plot hardens:

- The renderer interface, so a later QRhi or Metal backend can replace NanoVG on macOS or Windows.
- Text quality: NanoVG's built-in text is basic; Qt or FreeType shaping is under consideration.
- One display list for screen and export.
- Which NanoVG sources Glint vendors.

### D. Units across the C API

The in-memory representation is decided: dimension exponents plus scale, and strict SI prefixes. Still to settle: how a unit crosses the C API (a string, a dimension vector plus scale, or both), and how an unknown unit is reported.

### E. File formats beyond HDF5

HDF5 is first. Still to settle: which other formats come later, and the schema versioning rules for reading an older Glint file after the format has changed.

## 18. Still open

These are the leftovers. Everything in section 16 is otherwise decided.

- Whether to lower the Qt 6.12 floor later.
- The proposed speed-budget numbers, and the GitHub-hosted "noticeably slower" threshold.
- Scatter density rule and switch-over count.
- Concepts A through E.
- Export libraries and their licenses.
- Live protocol message layout.
- Celsius and the full built-in unit list.
- Mute style, mouse bindings, richer table features, later plot-type order.
- Whether the live socket lands with the first viewer or with the real-time milestone.
- Text shaping path (Qt, FreeType, or another).

## 19. Terms used in this document

| Term | Meaning |
| --- | --- |
| ABI | The binary shape of a library interface: which functions exist and how arguments are passed. Callers break if it changes carelessly. |
| API | The functions a programmer calls. |
| Benchmark | A timed test with a pass/fail limit. |
| BYOL | Bring your own language: the user writes code in Julia, Python, or another language, and Glint plots. |
| CI | Continuous integration: GitHub builds and tests each pull request. |
| Decimation | Drawing fewer marks than there are samples, without changing what the screen shows. |
| Display list | A list of drawing commands produced by layout, consumed by a renderer. |
| GPU | The graphics processor. The screen path draws there. |
| GPL / LGPL / MIT / zlib | Software licenses. MIT and zlib are permissive. LGPL allows linking under conditions. GPL requires the combined distributed program to follow GPL. |
| HDF5 | A file format for scientific data, with groups and datasets inside one file. |
| Lock-free | Threads coordinate without a mutex, so one thread cannot stall the other by holding a lock. |
| NanoVG | A small GPU vector drawing library, zlib-licensed. |
| Ring buffer | A fixed array used in a loop for streaming samples. |
| Unix domain socket | A local connection between two programs on the same machine, without using the network. |
| Wave | Igor's name for a data array, used here for the same idea. |

## 20. Sources

Owner's notes, follow-up, and decisions of 1 January 2027. NanoVG `LICENSE.txt` and `src/nanovg.h` from the memononen/nanovg repository. NanoVG author reply on GitHub issue 482: "NanoVG does not support drawing dashed lines." HDF5 license text from The HDF Group. Qt 6.12 licensing page, for the note that Canvas Painter is GPL-3.0 and is not used.

No performance figures in this document are taken from Igor Pro, JMP, Makie, or NanoVG.
