# Glint design

Status: design stage. This document is for the owner and for outside reviewers. Items marked **TBD** are not decided. Where the owner has not decided, the working rule is: take the best guess, and design it so it can be tweaked easily.

Glint is a planned open-source toolkit for interactive, publication-quality plots. The source is MIT-licensed. The implementation language is C++20. The planned screen path is Glint's own drawing layer on NanoVG, hosted in a Qt 6.12 Widgets window on Linux first. Julia and Python are equally primary. Other languages reach Glint through a plain C API.

This design follows the owner's notes and decisions through the evening of 1 January 2027. It does not invent performance numbers for Igor Pro, JMP, Makie, NanoVG, or any other existing tool. Where those tools are mentioned, the wording follows the owner's own experience, or a cited public source.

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
| Core library | Waves, units, tables, selection, later plots. No window required for the data model. |
| Screen renderer | Glint's own drawing layer on NanoVG, on the GPU. |
| Export | PNG, JPEG, GIF, PDF, SVG, and other formats, with the same look as the screen. Raster export has a resolution multiplier. |
| C API | A shared library with a stable plain C interface. The first C API is data-only. |
| Viewer app | Opens plots from HDF5 experiment files, or from a live local connection. The data table and the Data Browser are windows inside the viewer. |

Code stays in the user's language. Glint plots. The owner wants either a direct call from Julia, Python, or another language, or an HDF5 file that a compiled Glint tool opens.

## 3. Speed

Speed is priority 1. A requirement, not a hope.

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

These numbers are proposals. The owner named the only official benchmark machine. He did not separately confirm each number. They are not measurements of Glint, and they are not measurements of Igor, JMP, or Makie. Glint does not exist yet.

A **benchmark** is a small program that times one operation.

The only official benchmark machine is the owner's XPS desktop: i9-14900K, RTX 4070, Linux Mint. Speed iterations are tested there. Absolute budgets, once accepted, are judged on that machine. If it is used as a self-hosted runner, it runs only on manual trigger or on trusted branches, never on fork pull requests.

GitHub-hosted CI runs correctness tests. It may also run relative timing, comparing a change with the base commit. That timing is non-blocking: it does not fail the pull request. GitHub machines are not the XPS desktop, and they are not used to accept or reject a speed budget.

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

If a budget measured on the XPS desktop is missed, the fix is faster code or an explicit owner decision to change the budget. Weakening the benchmark is not a fix.

### 3.4 What "feel instant" means in the code

- Startup does not compile shaders or scan fonts on the first interaction if that work can be done once, earlier, or cached. Exact startup tactics are **TBD** after the first viewer exists and can be timed.
- Pan and zoom change a transform. They do not rebuild the wave.
- Decimation and cache lookup are proportional to the visible columns and the chosen cache level, not to a full redraw of every sample when the wave is huge.
- The live path does not take a lock that the acquisition thread can block on for a long time. See section 9.

## 4. Data model

The data model comes first. Plots, tables, the C API, and HDF5 files all sit on it. If the model is wrong, every later piece inherits the mistake.

Glint has two data objects:

- A **Wave**: an array plus a name, x-scaling, units, and a note.
- A **Table**: a named collection of equal-length waves. Those waves are the columns. A table is like a dataframe whose columns carry scaling, units, and notes, plus JMP row states.

Arbitrary Igor-style plots of waves are the priority. A plot of waves never requires a table. Overlays across different lengths work through x-scaling.

### 4.1 Wave

A **wave** is Igor's name for the standard array. Glint uses the same word.

A wave holds:

- A 1-D or 2-D array of numbers. The first element type is IEEE 64-bit float (`double`). Other normal C and C++ numeric types, including integers, come later.
- An optional name.
- An optional note (free text).
- Optional units for the values, and optional units for the x axis. See section 5.
- Cached statistics: at least count, minimum, maximum, mean. Whether standard deviation and others are cached is **TBD**. The owner thinks Igor computes wave statistics at creation and stores them, and he said he could be wrong about that. Glint will compute them when the wave is created or changed, store them on the wave, and recompute when the data change. A benchmark on the XPS desktop will check that reading a cached statistic does not rescan the array.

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

A table's columns are waves of equal length. Rows line up: row `i` is index `i` in every column. That is what row-based linked selection needs.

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

Only equal-length waves can form a table. Allowing unequal lengths by padding is **TBD**.

A wave can exist without a table. The Data Browser is how a user finds waves and groups equal-length ones into a table. See section 4.5.

### 4.3 Selection and muting

There is one shared **selection** model.

With nothing selected, everything draws normally.

Once any points or rows are selected, from a plot, a legend entry, or table rows, unselected points are muted. Muted means drawn with much lower contrast: blended toward the background, more transparent, or both, so the selected points stand out. Selected points may be emphasized, for example with slightly larger markers. The mute amount and the emphasis are configurable.

The default mute style is for reviewers. Until that review, the working guess is a strong blend toward the background plus lower opacity, stored as settings so the default can change without a rewrite.

Linked selection:

- By row, within a table. Selecting in any plot, legend, or table of that data highlights the selected rows everywhere that table is shown, and mutes the rest.
- By x-range, across waves. Brushing an x interval highlights the matching span in every wave with compatible x units, whatever its length.

The owner described JMP linked selection as insanely powerful, and as the thing that let him understand confusing data quickly.

### 4.4 Where markers and colors live

The owner accepted this rule.

Per-row marker, color, hidden, and excluded live on the table row, as JMP does. Per-trace style (the color and marker used when a row has no override) lives on the trace.

Why:

- The owner's use case is several plots of the same data. If the marker lived on one trace, the other plots would not see it.
- Linked selection already needs row identity on the table. Marker and color are the same kind of per-row fact.
- Igor-style overlays still work: a trace can have its own default color, line, and marker. A row override wins only when that row sets one.

A plot that is not tied to a table (a single wave, Igor-style) uses the trace style only.

### 4.5 How data enters Glint

Input paths:

- Plain arrays.
- Waves fully defined in Julia, Python, R, or C++ (name, scaling, units, note) before they are sent.
- Dataframes and tables from Julia (Tables.jl), Python (pandas or polars), and similar tools become Glint tables.

**Proposal for reviewers:** Apache Arrow as a candidate interchange format for tables across the C API and the live socket. Arrow is a columnar in-memory format. Its C Data Interface is a small set of C structures for handing those columns from one library to another. Public Arrow documentation describes that interface, and Arrow.jl, pandas, and polars document ways to import or export Arrow data. Whether Glint adopts Arrow, and whether the first table path needs it, is for reviewers. Until then, the C API can pass columns as plain arrays plus metadata, which is enough to start.

### 4.6 Data Browser

The viewer includes a Data Browser window modeled on Igor's:

- A tree of data folders and waves.
- An info pane showing type, rows, start, delta, x units, data units, size, modified time, and note.
- A small preview plot.
- A filter box.

From the browser, the user can select waves and group them into a table. The same action is available as a command and as an API message, so a script can do what the window can do.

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

Unknown or custom units are allowed. They work as labels. They have no special built-in conversion or dimension behavior. A known prefix on an unknown unit name is still just part of that label, unless a later rule says otherwise. That leftover is **TBD**.

Temperature starts with kelvin only. Degrees Celsius and degrees Fahrenheit come later.

When those offset scales are added, the design should follow the Unitful.jl and Pint model. Public documentation for those libraries, and for Mathematica, treats offset temperatures as a special case:

- Unitful.jl treats °C and °F as affine units. Converting an absolute temperature applies the offset. Arithmetic that would be ambiguous is an error. Temperature differences use kelvin.
- Pint has offset units, plus separate delta units such as `delta_degC`. Ambiguous operations raise an error. Subtracting two Celsius temperatures yields a delta.
- Mathematica distinguishes `DegreesCelsius` from `DegreesCelsiusDifference`.

The recommendation is to follow Unitful and Pint when °C and °F are added: convert absolute temperatures with the offset, refuse ambiguous arithmetic, and use an explicit difference unit or kelvin for deltas. The exact Glint spelling of a difference unit is **TBD**.

Glint does not try to be a full units system with every named derived unit in science. It knows dimensions, scale, a short list of names, and custom labels. More names can be added later without changing the representation.

How units cross the C API is still open. See section 18.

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
- Clicking a legend entry selects that item. Unselected items mute, as in section 4.3.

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

JMP-style interaction, as the owner described it, with desktop conventions where they differ:

- Lasso select and box select on a plot.
- Legend selection: click a legend item; unselected items mute; if a table is open, the matching rows highlight.
- Linked brushing: a selection in one plot appears in every other open plot of the same data, and in the table.
- A data-table viewer and editor, as a window inside the viewer, so plot and table stay tightly integrated. The owner said Igor's table can inspect and change data, but is not as polished as JMP's, and that selecting rows in the table and seeing them in the plots is very convenient. The first table milestone is: view the data, select rows, edit a cell, and see selection linked to plots. A richer table (formulas, column roles, and so on) is **TBD**.

### 7.1 Modifier keys

These follow standard desktop conventions. Consistency with common UX rules wins over copying JMP exactly.

- Click selects.
- Shift-click extends a range in tables, or adds to the selection.
- Ctrl-click, or Cmd-click on macOS, toggles individual items.
- Lasso or box with Shift adds. Lasso or box with Ctrl or Cmd toggles or subtracts. The exact toggle-versus-subtract rule is **TBD**.

Pan and zoom should feel like the easy pan and zoom the owner already likes. The exact pan and zoom bindings are **TBD**, and they must not fight the selection modifiers.

### 7.2 Table corner control

JMP has a corner control, and Glint copies that idea because the owner found the table useful:

The top-left corner cell of the table is split by a diagonal. Clicking above the diagonal clears the column selection. Clicking below it clears the row selection.

The purpose of column selection is **TBD**. The working guess is that it feeds context actions, such as plotting or hiding the selected columns.

## 8. Linked views, in one picture

```
        Table rows  (selected, hidden, excluded, marker, color)
              ^
              |
     shared Selection   (rows in a table, and x-range across waves)
              ^
     +--------+--------+
     |        |        |
   Plot A   Plot B   Legend / table / Data Browser
```

Any view can change the selection. All views read it. No view keeps a private copy that can drift.

With nothing selected, every view draws normally. With a selection, unselected points mute.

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
- Qt 6.12 is the floor.
- The interface exists so the GPU backend can be swapped later for macOS and Windows, for example a QRhi-based backend or a Metal backend. Which of those comes first is **TBD**.
- GPU drawing is required. There is no software fallback.

The NanoVG drawing-layer approach and the backend abstraction are for reviewers. The plan above is the working guess, kept behind the interface so it can be tweaked.

NanoVG's zlib license is compatible with an MIT project if the notice is kept and altered sources are marked as altered.

### 10.2 Text

Text quality is a design concern. NanoVG's built-in text loads TrueType fonts and draws glyphs from an atlas. That is enough for simple labels. It is a weak base for publication text: the public API does not document shaping for complex scripts, and glyph placement is the library's own.

Glint should consider shaping text with Qt or FreeType, then drawing the resulting glyphs. The text shaping approach is for reviewers. The choice must work on the export path too, so a tick label on screen and the same label in a PDF use the same shaped glyphs as far as the formats allow.

### 10.2.1 LaTeX math in labels (proposal)

**Proposal, for reviewers.** Axis labels, legends, and annotations may contain inline LaTeX math between dollar signs. Examples: `$\omega$ (rad/s)`, `$|S_{11}|$ (dB)`.

The math is laid out by an embedded library. That library draws through Glint's own renderer interface, so the screen path and the vector export path use the same boxes, glyphs, and rules. A TeX installation is not required for this path.

Candidate: MicroTeX, a C++ library whose main purpose is to display mathematical formulas written in LaTeX. Its README says the project is MIT, excluding fonts and XML resources under `res`, which have their own licenses. The library `LICENSE` file is the MIT license, copyright 2020 Nano Michael. Whether Glint can ship those bundled fonts, and under which notices, is **TBD** until those resource licenses are read. A similar library is acceptable if reviewers prefer it. MicroTeX's README also says it needs C++17; Glint is C++20, so that is not a conflict. Its own drawing backends include Qt and Cairo. Glint would not use those backends. It would implement MicroTeX's graphics interface on top of Glint's renderer interface, so export stays on the shared display list.

Scope model: matplotlib's mathtext. Matplotlib documents mathtext as a subset of TeX math, written between `$...$`, with no TeX installation required. That is a useful model of how much math Glint needs at first. The exact command list Glint supports is **TBD**.

Full TeX, using an installed TeX distribution, is a possible later optional export path. It is not the default, and it is not required to use Glint.

LaTeX covers math layout: where each symbol, fraction, and script sits. Plain-text shaping and font rasterizing are still needed underneath, for the words around the math and for the glyphs the math engine asks to draw. Section 10.2 still applies.

### 10.3 Export files

The owner wants export to many formats: PNG, JPEG, GIF, PDF, SVG, and others.

Raster formats (PNG, JPEG, GIF) can be a picture of the plot. PDF and SVG need vector output: lines and text that stay sharp when the page is scaled, not a screenshot.

Raster export has a resolution multiplier, in the Igor style the owner asked for:

- 1×, 2×, and 4× the screen resolution.
- An arbitrary DPI as well.

Screen and export must produce the same look: same layout, same ticks, same fonts as far as the formats allow, same trace order, same annotations.

Every export library must be license-compatible with MIT: a permissive license, or LGPL only through dynamic linking where that is unavoidable. Candidate libraries are **TBD** pending review. No export library is chosen in this document.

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
- The export backends turn the same commands into PDF, SVG, or a raster image, including a raster image at 2× or 4× or a chosen DPI.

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

Julia calls this with `ccall`. Python calls it with `ctypes` or `cffi`. R and other languages do the same.

The first C API is data-only: waves, units, tables, and selection. It does not open a window. Plotting through the C API comes after the XY chart exists.

A thin Julia package and a thin Python package are wrappers, not a second implementation. Both languages are equally primary. R is an input path as well.

### 11.2 Viewer and live connection

The standalone viewer opens:

- An HDF5 experiment file.
- A live local connection from another process, for example Julia or Python.

Earlier owner plan, kept as the working guess: a local socket (Unix domain socket on Linux, named pipe on Windows later) with a simple versioned message protocol, and shared memory later for large arrays behind the same protocol. The live connection transport is now also a question for reviewers. The protocol should stay the same whichever transport is used, so the choice can be tweaked.

The exact message layout is **TBD**. The protocol version is part of the first live connection.

The viewer is a tool on top of the library. It is not the only way to use Glint. A C++ program can use the C++ API. Julia and Python start with the data-only C API.

### 11.3 HDF5 experiment files

The owner likes that Igor can pack an experiment into one HDF5 file: data, plots, code, reports. He wants that capability.

HDF5 is the primary file format to start. Later: delimited text, binary, and others as needed. See concept E.

A Glint experiment file holds:

- Waves and tables.
- Plots, including full styling (axes, traces, legends, annotations).
- Notes.
- Code as plain text, including start-up scripts that recreate all plots and the whole workspace exactly as left, Igor-style.

HDF5 is a widely used scientific file format. Its license is BSD-style and can be used from an MIT project if the notice is kept.

The on-disk schema has a version number from the first file Glint writes. The format may change before 1.0. Readers use the version number to know what they are looking at.

### 11.4 Scripting

BYOL comes first: bring your own language. The focus is the API. Glint does not invent a new language.

Leave room for two later conveniences:

- A Jupyter-protocol connection, used to add GUI conveniences. Jupyter's protocol is a published way for a front end to talk to an existing language kernel.
- A command line in the viewer that shows the equivalent command for each GUI action, like Igor's history.

How those commands are spelled, and in which language the history is written, is **TBD**. The working guess is that the history uses the same commands the API already exposes, so the GUI does not grow a second vocabulary.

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
apps/viewer/            viewer, including the table window and Data Browser
bench/
tests/
```

The first implementation PR, if the owner approves, should still be small. The tree above is the destination, not a demand to create empty folders now.

The repository currently has only a placeholder library and one trivial test, so CI has something to build. That placeholder is not the start of the plotting library.

Core code uses portable C++ and standard library facilities. Linux-only APIs do not belong in the core. Platform specifics, including Unix domain sockets versus named pipes, sit behind interfaces.

## 13. License and independent development

Glint source is MIT. Copyright (c) 2027 Numeric Solutions LLC.

The owner decided: develop independently, and keep the MIT license. MIT is important to him. He also decided not to use Qt Canvas Painter, so the project does not take on that module's GPL terms.

Consequences that follow from public license texts, not from legal advice:

- Qt Core, Gui, and Widgets are available under LGPL-3.0 or a commercial Qt license. LGPL allows use from an MIT or proprietary program if the Qt libraries stay replaceable (in practice, dynamic linking) and the LGPL notices are shipped.
- NanoVG is zlib-licensed. That license is permissive. Keep the notice. Mark altered NanoVG sources as altered.
- HDF5's BSD-style license is compatible with MIT, with the usual notice.
- The Arrow C Data Interface is published under the Apache License 2.0. That matters only if reviewers accept Arrow.
- Export libraries are not chosen yet. Each must be permissive, or LGPL used only by dynamic linking where unavoidable.
- Qt Canvas Painter is GPL-3.0 or commercial. Glint does not use it.

NanoVNA-Saver and nanovna-saver-cpp are GPL. Glint does not copy or port their code. The owner's wish is an independent MIT toolkit.

## 14. Milestone plan

Small PRs, one at a time. Each PR that adds behavior adds tests. Speed iterations that claim a budget are measured on the XPS desktop.

| Step | PR | Why this order |
| --- | --- | --- |
| 0 | Planning PRs: design, license, agent rules, placeholder CI. | Owner and reviewer reading before library code. |
| 1 | Core Wave, including `[i]`, `(x)`, uniform scaling, paired x, cached statistics. `double` only. No GUI. Tests. | Everything else stores waves. |
| 2 | Units: dimension vector, scale, strict prefix parse, custom unit labels, kelvin, axis label helper. Tests. | Axis labels and wave metadata need this before plots. |
| 3 | Table and Selection, including row state, mute settings, and x-range selection. No GUI. Tests. | Linked interaction depends on this. |
| 4 | Data-only C API for waves, units, tables, and selection. One Julia example and one Python example. | The first C API is data-only. Both languages are primary. The Julia example uses explicit `return`. |
| 5 | Min/max decimation and cached levels. No GUI. Tests that the min/max envelope matches the raw data. | Speed is priority 1. The XY plot must not be written against a "draw every point always" path that later has to be torn out. |
| 6 | XY chart: axes, pan, zoom, overlays, scale and offset, decimation, muting, NanoVG behind the renderer interface. | First visible plot. Needs steps 1–5. Arbitrary wave overlays are the priority. |
| 7 | HDF5 experiment files, including plain-text start-up scripts, then the viewer that opens them. | A file the viewer can open is more useful than an empty viewer. |
| 8 | Table window, Data Browser, and linked selection across plot, legend, table, and browser. | Needs selection and a plot. The table is not a separate app. |
| 9 | Movable, configurable legends, including compound legends. Axis dialog. Table corner control. | Interaction and publication styling, after the plot already works. |
| 10 | Drawing layer with axis, relative, and absolute anchors. | Needs stable axis coordinates from step 6. |
| 11 | Export: PDF and SVG, then PNG, JPEG, GIF with 1×/2×/4× and DPI, sharing the display list. | Needs the display list from the XY work. |
| 12 | C API for plotting, once the XY chart is stable. | The first C API stays data-only. |
| 13 | More plot types. | After XY, export, and selection, so new plot types inherit them. |
| 14 | Real-time ring buffers and live plotting. | After the static plot already meets the frame budget. |

Live connection transport waits on reviewer input if that review happens before step 7. Otherwise the working guess in section 11.2 stands, behind one protocol.

## 15. Testing and CI

Already required:

- Linux CI.
- GCC and Clang, Release, `-Werror`.
- A separate job with AddressSanitizer and UndefinedBehaviorSanitizer, leak detection on (`detect_leaks=1`).

When the library exists:

- Unit tests for waves, units, tables, selection, decimation, and layout. These are what GitHub-hosted CI must run.
- Optional non-blocking relative timing on GitHub-hosted CI.
- Official speed budgets and plot-look checks on the XPS desktop only.

CI does not yet install Qt or NanoVG. The placeholder does not need them. The first GUI PR adds Qt 6.12 to CI.

## 16. Owner decisions

Each item is resolved unless a leftover detail is marked **TBD**.

1. **Renderer license. Resolved.** Do not use Qt Canvas Painter. Build Glint's own drawing layer on NanoVG (zlib). Keep the whole project MIT. The detailed drawing-layer approach is for reviewers; the working guess is in section 10.
2. **Qt version floor. Resolved.** Qt 6.12 is the floor.
3. **GPU-only. Resolved.** No software fallback.
4. **Host. Resolved.** Qt Widgets, not Qt Quick.
5. **Python priority. Resolved.** Julia and Python are equally primary.
6. **HDF5. Resolved.** HDF5 is the primary file format to start. Later: delimited text, binary, and others as needed. The format may change before 1.0. Every file stores a version number.
7. **Scripting. Direction set.** BYOL first, with focus on the API. Leave room for a Jupyter-protocol connection and a viewer command line that records GUI actions. Experiment files store code as plain text, including start-up scripts. Command spelling is **TBD**.
8. **Export. Resolved in outline.** PNG, JPEG, GIF, PDF, SVG, and others. Raster export has 1×, 2×, 4×, and arbitrary DPI. Libraries and licenses are for reviewers.
9. **Windows and macOS. Resolved.** Linux first. macOS and Windows after Linux is in an OK state. Every decision must keep porting easy.
10. **Markers and colors. Resolved.** Section 4.4 is accepted.
11. **Excluded and hidden. Resolved.** JMP meaning. The two flags are independent.
12. **Benchmark machine. Resolved.** The XPS desktop is the only official benchmark machine. GitHub CI runs correctness tests and may run non-blocking relative timing. The proposed numbers in section 3.3 still need a yes or a change.
13. **Scatter density. Resolved.** A density view when zoomed out is accepted. The exact rule is **TBD**.
14. **Table tool. Resolved.** The table is a window inside the viewer. The Data Browser is also a viewer window.
15. **First C API. Resolved.** Data-only.
16. **Element types. Resolved.** `double` first. Other normal C and C++ numeric types later.
17. **Live transport. Working guess, now also for reviewers.** Earlier plan: local socket, versioned messages, shared memory later. Reviewers may change the transport. The protocol should survive that change.
18. **Waves and tables. Direction set.** Wave and Table as in section 4. Plots never require a table. Equal-length waves form a table. Padding is **TBD**. Arrow is a proposal for reviewers.
19. **Selection and muting. Direction set.** Nothing selected: draw normally. Then mute unselected points, with configurable mute amount and emphasis. Modifier keys follow desktop conventions. Exact lasso Ctrl/Cmd behavior is **TBD**. Default mute style is for reviewers.
20. **Units. Direction set.** Custom units are labels. Kelvin first. °C and °F later, following the Unitful/Pint model.

## 17. Known trade-offs

Speed, natural UX, and flexibility pull on each other. The design keeps the conflicts small in these ways:

- **Speed versus flexibility.** A wide API and many input formats can slow startup if everything loads at once. The core stays small. Extra formats and language wrappers load when used. Decimation and caches keep interaction cost tied to the screen, not to the raw length of every wave.
- **Speed versus UX.** Muting, linked selection, and a Data Browser add work on each click. That work uses the shared selection and cached geometry, and it stays inside the interaction budget. If a UX feature would miss the budget, that conflict is flagged rather than hidden.
- **Flexibility versus UX.** Many options can make the default path harder. Defaults follow common desktop rules. Extra power sits behind commands, settings, and the API, so the first click still does the obvious thing.
- **Owning the drawing layer versus using a toolkit painter.** Owning the layer costs more design work. It keeps the MIT license, and it leaves room for legends and export that a borrowed painter might not fit. The renderer interface keeps a later backend swap possible.

## 18. Still open

- The proposed speed-budget numbers in section 3.3.
- Scatter density rule and switch-over count.
- Whether unequal-length waves can form a table by padding.
- Purpose of column selection.
- Exact lasso Ctrl/Cmd toggle versus subtract.
- Pan and zoom mouse bindings.
- How units cross the C API.
- Custom-unit prefix rule.
- Spelling of temperature-difference units, when °C and °F arrive.
- Live protocol message layout.
- Command-history language and spelling.
- Richer table features, later plot-type order.
- Which NanoVG sources Glint vendors.
- Schema rules for reading an older Glint file after the format has changed.
- LaTeX math library, math subset, and the licenses of any bundled math fonts.

## 19. For reviewers

Please comment on these. The owner's default, where he has not decided, is to take the best guess and keep the design easy to tweak.

1. **Renderer and drawing layer (concept C).** NanoVG behind Glint's renderer interface, hosted in a Qt Widgets OpenGL widget on Linux first, with a later backend swap for macOS and Windows. Is that the right split?
2. **Text shaping.** NanoVG's built-in text is basic. Qt, FreeType, or another shaping path?
3. **LaTeX math in labels.** Inline `$...$` math in axis labels, legends, and annotations, laid out by an embedded library that draws through Glint's renderer interface, with no TeX installation required. Is MicroTeX, or a similar library, the right candidate? Is matplotlib's mathtext a good model of scope? Should full TeX be a later optional export path?
4. **Live connection transport.** Local socket, shared memory, or another path? The working guess is a socket first, shared memory later, one protocol.
5. **Arrow as table interchange** across the C API and the socket.
6. **Export libraries and licenses.** Candidates must stay compatible with MIT.
7. **Default muting style.** How far to blend toward the background, how much transparency, and whether selected markers grow.
8. **Anything else that looks missing.**

## 20. Concepts to settle early

This is a living list.

### A. Waves, tables, and data input

Updated in section 4. Remaining discussion: padding for unequal lengths, Arrow as interchange, and the Data Browser details that are still **TBD**.

### B. Scripting model

BYOL first. Leave room for Jupyter-protocol GUI conveniences and a viewer command line. Experiment files store plain-text start-up scripts. Remaining discussion: command spelling, and how a Jupyter connection attaches without becoming a new language.

### C. Drawing layer on NanoVG

For reviewers. Working guess in section 10: renderer interface, NanoVG backend, one display list for screen and export, text shaping still open, and inline LaTeX math as a proposal in section 10.2.1.

### D. Units

Representation is decided: dimension exponents plus scale, strict SI prefixes, custom units as labels, kelvin first. Remaining discussion: C API crossing, and the later °C/°F difference-unit spelling.

### E. File formats beyond HDF5

HDF5 first. Later delimited text, binary, and others as needed. Remaining discussion: schema versioning rules when an older file is opened.

## 21. Terms used in this document

| Term | Meaning |
| --- | --- |
| ABI | The binary shape of a library interface: which functions exist and how arguments are passed. Callers break if it changes carelessly. |
| API | The functions a programmer calls. |
| Apache Arrow | A columnar in-memory format for tables, with a C Data Interface for handing columns between libraries. |
| Benchmark | A timed test. Official Glint speed numbers are judged only on the XPS desktop. |
| BYOL | Bring your own language: the user writes code in Julia, Python, or another language, and Glint plots. |
| CI | Continuous integration: GitHub builds and tests each pull request. |
| Dataframe | A table of named columns, as in pandas, polars, or a Julia Tables.jl table. |
| Decimation | Drawing fewer marks than there are samples, without changing what the screen shows. |
| Display list | A list of drawing commands produced by layout, consumed by a renderer. |
| DPI | Dots per inch: how many pixels an exported raster image uses for each inch of page. |
| GPU | The graphics processor. The screen path draws there. |
| GPL / LGPL / MIT / zlib | Software licenses. MIT and zlib are permissive. LGPL allows linking under conditions. GPL requires the combined distributed program to follow GPL. |
| HDF5 | A file format for scientific data, with groups and datasets inside one file. |
| Jupyter protocol | A published way for a front end to talk to an existing language kernel. |
| LaTeX math | Math written in LaTeX, such as `$\omega$`. Layout means deciding where each symbol sits. |
| mathtext | Matplotlib's built-in subset of TeX math. It needs no TeX installation. |
| Lock-free | Threads coordinate without a mutex, so one thread cannot stall the other by holding a lock. |
| NanoVG | A small GPU vector drawing library, zlib-licensed. |
| Ring buffer | A fixed array used in a loop for streaming samples. |
| Unix domain socket | A local connection between two programs on the same machine, without using the network. |
| Wave | Igor's name for a data array, used here for the same idea. |

## 22. Sources

Owner's notes, follow-up, and decisions of 1 January 2027, including the evening update. NanoVG `LICENSE.txt` and `src/nanovg.h` from the memononen/nanovg repository. NanoVG author reply on GitHub issue 482: "NanoVG does not support drawing dashed lines." HDF5 license text from The HDF Group. Qt 6.12 licensing page, for the note that Canvas Painter is GPL-3.0 and is not used. Apache Arrow C Data Interface documentation. Unitful.jl temperature documentation. Pint temperature-conversion documentation. Wolfram Language documentation on temperature units and temperature-difference units. MicroTeX `LICENSE` and README from NanoMichael/MicroTeX, including the note that fonts and XML resources under `res` have their own licenses. Matplotlib mathtext documentation.

No performance figures in this document are taken from Igor Pro, JMP, Makie, or NanoVG.
