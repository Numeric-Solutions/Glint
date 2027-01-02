# Data model, selection, and units

This file is the detailed data spec. The overview is in [DESIGN.md](../DESIGN.md). Items marked **TBD** are not decided.

The data model comes first. Plots, tables, the C API, and HDF5 files all sit on it. If the model is wrong, every later piece inherits the mistake.

Glint has data folders, waves, and tables.

- A **data folder** is a named node in a tree, like Igor's data folders. Folders hold waves, tables, and other folders.
- A **Wave**: an array plus a name, x-scaling, units, and a note.
- A **Table**: a named collection of equal-length waves. Those waves are the columns. A table is like a dataframe whose columns carry scaling, units, and notes, plus JMP row states.

Arbitrary Igor-style plots of waves are the priority. A plot of waves never requires a table. Overlays across different lengths work through x-scaling.

## Data folders

Data folders are in the model from step B.

- One root folder always exists. Every wave and table lives in a folder.
- A name is unique inside its folder. The same name may be used in two different folders.
- The API addresses an object by a path. The path separator is **TBD**.
- The HDF5 experiment file stores the same tree as HDF5 groups. The exact group names are **TBD**.
- The Data Browser shows the folder tree.

Igor's public data-folder documentation describes a root folder, nested folders, and paths. Glint keeps the tree idea. It does not copy Igor's command language.

## Persistent IDs

Waves, tables, traces, and rows have persistent IDs. An ID stays the same when the object is renamed, and when a table is sorted. Plots, selection, cursors, and files refer to IDs. Names are for people. Removing a trace does not renumber the other traces.

A trace refers to a wave, and optionally to a table context. The optional X wave is stored on the trace. The table context is what lets a trace use that table's row state (hidden, excluded, labeled, marker, color) and take part in linked selection. A trace can also refer to error waves. See [plots](plots.md).

Sorting a table changes the view only. It does not change storage order, row IDs, or the data.

Sending data to an existing path replaces the values and keeps the wave ID. Plots of that wave update in place.

Deleting a wave that a plot uses is allowed. Glint names the plots that use it, then deletes it. The delete can be undone.

## Wave

A **wave** is Igor's name for the standard array. Glint uses the same word. A wave lives in a data folder.

A wave holds:

- A persistent ID.
- A 1-D or 2-D array. The first element type is IEEE 64-bit float (`double`). Before step F, Glint also has one UTF-8 text column type. A text column is treated as categories. Integer, boolean, and date columns on import are converted, or refused with a clear message. They are never dropped silently. Other numeric types, and a missing value distinct from NaN, come later.
- An optional name.
- An optional note (free text).
- Optional units for the values, and optional units for each coordinate dimension. See Units below.
- Cached statistics: at least count, minimum, maximum, mean. Whether standard deviation and others are cached is **TBD**. The owner thinks Igor computes wave statistics at creation and stores them, and he said he could be wrong about that. The second Opus review found nothing in the Igor manual confirming that Igor stores statistics on the wave. Glint updates cached statistics incrementally when samples change, and computes them in the background for a large load. Raw wave statistics do not depend on a table's excluded rows. A table's statistics do.

X axis, two forms, matching the owner's notes:

1. **Uniform x-scaling.** The wave stores `x0` (the x of index 0) and `dx` (the spacing). Then `x(i) = x0 + i * dx`. A single y-value array can carry both x-scaling and y-scaling. The x-scaling must be uniform. This is the Igor rule the owner described.
2. **Paired x-wave.** The user supplies a separate wave of x values, same length. The pairing is stored on the trace. The x values need not be uniform, and they need not be sorted. Storage order is kept. Loops and hysteresis traces depend on that order. Lookup on unsorted x refuses an ambiguous result. It does not sort a loop. Igor uses a separate interpolation function for XY data and warns about nonmonotonic x (Igor Pro 9.03, II-78). Paired lookup is a Glint choice.

Access, as in Igor:

- `[i]` returns the y value at integer index `i`. Out of range is an error, not a wrapped index.
- `(x)` returns the interpolated y value at scaled coordinate `x`. `x` need not be an integer, and need not land on a sample. The default interpolation is linear between the two neighboring samples. Other interpolation methods are **TBD**.
- For a uniform wave, `(x)` uses `x0` and `dx`. For a paired x-wave, `(x)` searches the x wave. If more than one sample matches, the lookup is refused.

2-D waves are in the model from the start, because images and heat maps need them. Each dimension of a 2-D wave has its own coordinates and its own units. The first plots can ignore 2-D until that milestone.

Waves of different lengths can share an x-scaling range. In Igor, a 10 000-point scan and a 50-point scan over the same distance overlay with no extra user work. Glint keeps that.

## Table

A table's columns are waves of equal length. Rows line up: row `i` is index `i` in every column. That is what row-based linked selection needs. Each row has a persistent ID.

Each row has state, stored on the table, not copied into every plot:

- selected
- hidden
- excluded
- labeled
- marker
- color

The owner chose JMP's meaning for excluded and hidden, and the two flags are independent:

- **Excluded** removes the row from statistics and calculations.
- **Hidden** removes the row from plots.
- A row can be excluded, hidden, both, or neither.

**Labeled** shows a label on the plot for that row. The label text comes from one or more chosen columns, joined with commas. When no label column is chosen, the label is the row number. See [plots](plots.md).

Glint keeps excluded rows visible in plots by default. The excluded and hidden flags stay independent. Excluded points are drawn distinctly, for example hollow. The exact mark is **TBD**. The table shows a row-state icon beside the row number.

Most JMP platforms keep an excluded point visible. The JMP help page *Exclude Rows in Data Tables* says that, in most cases, excluding a row does not hide it in plots. Graph Builder is the exception: it treats excluded rows as both hidden and excluded (JMP help, *Exclude Rows in Data Tables*; *Element Types and Options*). Glint uses one rule in every plot.

Hidden points cannot be picked or lassoed. JMP's lasso help says hidden points are not selected (JMP help, *Select an Irregularly Shaped Area*).

Right-click on a row offers Hide, Exclude, Show all, and Clear row states. The hidden count is clickable.

Selection results and cursor ranges include the excluded flags, so Julia or Python can honor them. Tests cover all four combinations of hidden and excluded.

Only equal-length waves can form a table. Allowing unequal lengths by padding is **TBD**.

A wave can exist without a table. The same wave may also appear in more than one table. Editing a shared wave changes every table that uses it. Glint shows a quiet note. It does not prompt on every edit.

The Data Browser is how a user finds waves and groups equal-length ones into a table.

## Selection and muting

There is one shared **selection** model. Three things are distinct:

- **Trace focus.** Which trace a click or a cursor is working with. Focus alone does not select rows.
- **Row selection.** Selected rows in a table, or selected sample indices on a plot that has no table.
- **X-interval.** An explicit gesture that selects a span of x. It is not the same as selecting rows.

With nothing selected, everything draws normally.

Once any points or rows are selected, unselected points in the related views are muted. Muting never applies to an unrelated plot.

A plot with no table selects by sample index. That selection links to other plots of the same wave. Row linking is added when a table exists.

A pick on a standalone wave stays local, unless the user has linked that wave to other views.

A legend click selects the rows or samples that the legend entry represents. With two Y columns from the same table, clicking one trace's legend entry does not select the other trace. Compound-legend clicks follow the mapping in [plots](plots.md).

An explicit key match between two tables propagates selection only. A virtual join, which would show another table's columns, is later. See [ROADMAP.md](ROADMAP.md).

Default mute style, to try first and then revisit if needed:

- Blend unselected colors about 70% toward the background.
- Leave opacity unchanged.
- Draw selected points last.
- Give selected points a contrasting outline.
- Draw selected markers about 15% larger.
- Show the selected count and the hidden count.

These defaults are configurable.

Linked selection:

- By row ID, within one table. Selecting in any plot, legend, or table of that data highlights the selected rows everywhere that table is shown, and mutes the rest of that table's views.
- Across tables only through an explicit key match. Two tables do not share a selection just because their row numbers happen to line up.
- By x-range, only within compatible units and coordinate groups. Brushing an x interval highlights the matching span in every wave whose x units and coordinates are compatible, whatever its length.

Modifier keys:

- A plain click or lasso replaces the selection.
- Shift adds.
- Ctrl, or Cmd on macOS, toggles.
- Clicking empty space clears the selection.
- The first Escape cancels the current gesture. The next Escape clears the selection.

The owner described JMP linked selection as insanely powerful, and as the thing that let him understand confusing data quickly.

## Where markers and colors live

The owner accepted this rule.

Per-row marker, color, hidden, and excluded live on the table row, as JMP does. Per-trace style (the color and marker used when a row has no override) lives on the trace.

Why:

- The owner's use case is several plots of the same data. If the marker lived on one trace, the other plots would not see it.
- Linked selection already needs row identity on the table. Marker and color are the same kind of per-row fact.
- Igor-style overlays still work: a trace can have its own default color, line, and marker. A row override wins only when that row sets one.

A plot that is not tied to a table (a single wave, Igor-style) uses the trace style only.

## How data enters Glint

Input paths:

- Plain arrays.
- Waves fully defined in Julia, Python, R, or C++ (name, scaling, units, note) before they are sent.
- Dataframes and tables from Julia (Tables.jl), Python (pandas or polars), and similar tools become Glint tables. A text column is kept as text. An integer, boolean, or date column is converted or refused with a clear message. It is never dropped silently.
- Apache Arrow as an optional input path for tables. See [interop](interop.md).

## Data Browser

The viewer includes a Data Browser window modeled on Igor's:

- A tree of data folders, waves, and tables.
- An info pane showing type, rows, start, delta, x units, data units, size, modified time, and note.
- A small preview plot.
- A filter box.

From the browser, the user can select waves and group them into a table. The same action is available as a command and as an API message, so a script can do what the window can do.

The shortest path from data to an overlay:

- **Plot** draws the selected Y waves on a new plot. An X wave is optional. The target axis pair can be named.
- **Append** adds the selected Y waves to an existing plot, on a named axis pair.
- Compatible units are converted before the overlay. A unit mismatch is flagged, and the overlay is refused until the user accepts it or fixes the units.

The viewer's data tree is the master copy of the data. See [interop](interop.md).

## Units

Units are optional. A wave with no units is valid. The owner does not want to go overboard. He does want the library to be unit-aware.

The model distinguishes four cases from the start:

- **Absent.** No unit was given. This is not the same as dimensionless.
- **Dimensionless.** The quantity has no dimension, such as a ratio or a count of cycles.
- **Known.** A unit Glint can convert, with dimensions and a scale.
- **Opaque.** A label Glint stores and shows, and does not convert. Custom units start here.

Representation for known units, kept small:

- A **dimension vector**: seven exponents, one for each SI base dimension (mass, length, time, electric current, temperature, amount of substance, luminous intensity). Length in metres is `(0, 1, 0, 0, 0, 0, 0)`. Frequency is time to the power −1.
- A **scale factor** to SI. One millimetre is length with scale `0.001`.

Whether exponents may be fractional is **TBD**.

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

A known prefix on an opaque unit name is still just part of that label, unless a later rule says otherwise. That leftover is **TBD**.

Temperature starts with kelvin only. Absolute temperature and a temperature difference are distinguished from the start, even while only kelvin is implemented. Degrees Celsius and degrees Fahrenheit come later.

When those offset scales are added, the design follows the Unitful.jl and Pint model. Public documentation for those libraries, and for Mathematica, treats offset temperatures as a special case:

- Unitful.jl treats °C and °F as affine units. Converting an absolute temperature applies the offset. Arithmetic that would be ambiguous is an error. Temperature differences use kelvin.
- Pint has offset units, plus separate delta units such as `delta_degC`. Ambiguous operations raise an error. Subtracting two Celsius temperatures yields a delta.
- Mathematica distinguishes `DegreesCelsius` from `DegreesCelsiusDifference`.

The recommendation is to follow Unitful and Pint when °C and °F are added: convert absolute temperatures with the offset, refuse ambiguous arithmetic, and use an explicit difference unit or kelvin for deltas. The exact Glint spelling of a difference unit is **TBD**.

Glint does not try to be a full units system with every named derived unit in science. It knows dimensions, scale, a short list of names, and opaque labels. More names can be added later without changing the representation.

How units cross the C API is still open. See [interop](interop.md).
