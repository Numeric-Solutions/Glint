# Plots, axes, traces, cursors, and labels

This file is the first-pass plot spec. The overview is in [DESIGN.md](../DESIGN.md). Features that wait for a later pass are in [ROADMAP.md](ROADMAP.md). Items marked **TBD** are not decided.

The data model and the axis model include these settings from the start, even when the first drawing PR shows only a subset. A later dialog then edits stored settings. It does not invent a new model.

## First XY plot

The first plot is XY. It supports Igor-style overlays:

- Dozens of traces on one plot.
- Move a trace to another axis.
- Per-trace x and y scale, and per-trace x and y offset.
- Waves of different lengths on the same x range, with no extra user work.

Hover readout and markers are included. Cursors A and B are first-class. See below.

## Axis settings

Each axis stores these settings from day one:

- Scale type: linear or log. Date/time axes are later. See [ROADMAP.md](ROADMAP.md).
- Range: minimum and maximum, or automatic.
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

A log axis cannot show zero or a negative value. How those samples are drawn, or left out, is **TBD**.

The first XY milestone needs pan, zoom, linear and log scale, and readable automatic ticks. The other settings are stored from the start. The full axis dialog can come in a later first-pass PR.

## Figure size and aspect ratio

A plot stores a physical figure size from the start:

- Size in inches, centimetres, or points.
- Mode: absolute size, fixed aspect ratio, or follow the window.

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

Each trace also chooses whether a line breaks at NaN or a missing value, or connects across it. M4 treats a break as the end of a continuous run. A trace that connects across a gap is one run for drawing, and the gap rule for that case is **TBD**.

## Error bars

A trace can reference error values in y, in x, or both. For each direction the error can be:

- separate plus and minus waves
- one wave used for both plus and minus
- a constant
- a percentage of the point's value

Error shading and error ellipses are later. See [ROADMAP.md](ROADMAP.md).

The error waves are part of the trace model from the start. Drawing error bars is a first-pass item, placed with styling after the minimal XY plot works.

## Cursors A and B

The owner uses Igor-style cursors constantly. Glint treats cursors A and B as first-class.

- A cursor attaches to a point on a trace.
- A readout panel shows the exact x and y of each attached cursor, and the differences between A and B.
- A cursor moves by drag, and by the keyboard. The exact keys are **TBD**. Arrow keys are the working guess, because that is a common desktop rule.
- The A-B range is available through the API and the live connection, so Julia or Python can use it, for example as a fit range.

Igor's public graph documentation describes cursors A and B, an info panel, and using the A-B range to set a curve-fit range. Glint's analysis itself stays in Julia or Python. See [ROADMAP.md](ROADMAP.md).

More cursor pairs are **TBD**.

## Tags and labeled rows

A tag is a label attached to one data point on a trace. It can optionally show that point's values. This follows the owner's description of Igor tags. Igor's public `Tag` documentation describes an annotation attached to a point on a trace.

A table row can also be **labeled**. A labeled row shows a label on the plot. The label text comes from a chosen column. JMP's public row-state documentation describes a Labeled state that places labels from a designated Label column. Which column is the label column is stored on the table. The default, when no column is chosen, is **TBD**.

## Legends

Legend symbols reflect each trace's line and marker style. When the style changes, the legend updates automatically.

Legend gestures are in [interaction](interaction.md). Compound legends, where color represents one column and marker represents another, stay in the first pass.

## Annotations in the first pass

The first-pass drawing layer is small: lines, arrows, boxes, and text, anchored in axis coordinates, relative coordinates, or absolute coordinates. Exact default styles are **TBD**. A fuller drawing layer is on the roadmap.
