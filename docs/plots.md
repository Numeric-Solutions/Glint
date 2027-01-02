# Plots, axes, traces, and labels

This file is the first-pass plot spec. Cursor rules are in [cursors.md](cursors.md). The overview is in [DESIGN.md](../DESIGN.md). Features that wait for a later pass are in [ROADMAP.md](ROADMAP.md). Items marked **TBD** are not decided.

The data model and the axis model include these settings from the start, even when the first drawing PR shows only a subset. A later dialog then edits stored settings. It does not invent a new model.

## First XY plot

The first plot is XY. It supports Igor-style overlays:

- Dozens of traces on one plot.
- Move a trace to another axis.
- Per-trace x and y scale, and per-trace x and y offset.
- Waves of different lengths on the same x range, with no extra user work.

Each trace has a persistent ID. Removing a trace does not renumber the others.

The optional X wave is stored on the trace, so one Y wave can be plotted against two different X waves.

A trace can be hidden. A hidden trace has a choice: include it in autoscale, or leave it out. Igor has both hide and the autoscale choice (Igor Pro 9.03, II-303).

A trace can be changed or removed from the plot. The Data Browser actions that create an overlay are in [data model](data-model.md).

`plot(y)` opens a new plot by default. When a plot name is given, it reuses that plot.

Hover readout and markers are included. Cursors A and B are first-class. See [cursors](cursors.md).

## Axis settings

Axes are stored as a list. Each axis has an edge, and a start and end fraction of the plot area. The first pass draws only the four standard axes: bottom, top, left, and right. Storing the list now avoids a file-format change when stacked plots arrive. Igor uses axis fractions for stacked plots (Igor Pro 9.03, II-307 and II-325).

Each axis stores these settings from day one:

- Scale type: linear or log. Date/time axes are later. See [ROADMAP.md](ROADMAP.md).
- Range: minimum and maximum.
- Each end of the axis is separately automatic or fixed. Zooming makes the ends it changes fixed. Autoscale makes them automatic again. Igor scales each end on its own (Igor Pro 9.03, II-287).
- Reversed: the minimum and maximum are swapped, so the axis runs the other way.
- Axis label, font, font size, orientation, and distance from the axis.
- Number format.
- Tick placement: inside, outside, or crossing.
- Minor ticks on or off.
- Tick count, including an automatic mode. Automatic ticks tighten as the user zooms in.
- Major grid on or off.
- Minor grid on or off.
- Mirror the axis on the opposite side.
- Axis color.
- Axis line thickness. The default is **TBD**.

Scale type affects three things, and all three use the same mapping:

- Tick positions and tick labels.
- Pan and zoom. A drag moves the axis in the mapped coordinate, so a log axis zooms by ratio.
- M4 binning. A pixel column is a strip of the mapped coordinate. On a log axis, bins follow the log mapping. See [speed](speed.md).

Pan and zoom leave the affected axis ends fixed until the user autoscales.

**Autoscale Y to visible X range** sets the Y axis from the samples whose X falls inside the current X range.

A log axis cannot show zero or a negative value. Those samples are left out and treated as a gap. The plot shows a short note, "n points not shown."

Step D draws superscript, subscript, and Greek letters in labels. It also draws one shared ×10^n at the end of the axis, not inside the axis label. Igor's manual notes that a factor written inside the label can be ambiguous (Igor Pro 9.03, II-319). Log axes use 10^n tick labels. Full LaTeX math is later. See [rendering](rendering.md) and [ROADMAP.md](ROADMAP.md).

The first XY milestone needs pan, zoom, linear and log scale, and readable automatic ticks. The other settings are stored from the start. The full axis dialog is a later first-pass step.

## Figure size and aspect ratio

Figure size means the outside size of the figure, including the margins.

A plot stores:

- Outside size in inches, centimetres, or points.
- Mode: absolute size, fixed aspect ratio, or follow the window.
- Four margins: left, right, top, and bottom. Each margin is automatic or fixed.

Export and clipboard copy use this size. "Same as window" in the export dialog means the current window size. A custom export size does not have to change the stored figure size. Whether a custom export size is remembered is **TBD**.

## Trace display modes

Each trace chooses one display mode:

- lines
- markers
- lines and markers
- dots
- sticks
- bars
- fill to zero
- fill to another trace

Each trace also chooses whether a line breaks at NaN, a missing value, or a hidden row, or connects across it. Lost live samples always break the line. They are never bridged.

Lines across hidden rows follow that gap setting. If the setting breaks the line, the plot differs from JMP Graph Builder, whose Line element connects across hidden rows (JMP help, *Line*).

Fill between two traces that do not share the same x samples is rejected with a clear message when the geometry is ambiguous. The exact fill rule for unequal grids is **TBD**.

## Error bars

A trace can reference error values in y, in x, or both. For each direction the error can be:

- separate plus and minus waves
- one wave used for both plus and minus
- a constant
- a percentage of the point's value

Error bars are drawn from their own samples. A discarded line point does not drop an error bar. Autoscale includes the error-bar ends.

Error bars as the square root of the value, error shading, and error ellipses are later. See [ROADMAP.md](ROADMAP.md).

The error waves are part of the trace model from the start. Drawing error bars is a first-pass item, after the export dialog and the axis dialog.

## Tags and labeled rows

A tag is a label attached to one data point on a trace. It can optionally show that point's values. This follows the owner's description of Igor tags. Igor's public `Tag` documentation describes an annotation attached to a point on a trace.

A table row can also be **labeled**. A labeled row shows a label on the plot. The label text comes from one or more chosen columns. Several label columns are joined with commas. When no label column is chosen, the label is the row number. JMP uses the row number, and joins several label columns with commas (JMP help, *Label Rows and Columns*).

## Legends

Legend symbols reflect each trace's line and marker style. When the style changes, the legend updates automatically.

Legend gestures are in [interaction](interaction.md).

A compound legend maps one column to color and another to marker. The mapping rules:

- A numeric column is split into ranges, or into distinct values. The rule used is stored on the legend. The default split is **TBD**.
- A text column maps each distinct value to a style.
- A row override of color or marker wins over the legend mapping.
- A click on a compound legend entry selects the rows that match that entry's color and marker together.

## Annotations in the first pass

The first-pass drawing layer is small: lines, arrows, boxes, and text, anchored in axis coordinates, relative coordinates, or absolute coordinates. Exact default styles are **TBD**. A fuller drawing layer is on the roadmap.

## Replacing data

Sending data to an existing path replaces the values and keeps the wave ID. Every plot of that wave updates in place, and keeps its style, zoom, tags, and cursors. See [interop](interop.md).
