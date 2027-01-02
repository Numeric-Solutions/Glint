# Roadmap

These features are not in the first pass. Each item is one line. A source is named only where a review or the owner named one. Items marked **TBD** are not decided.

The first pass is the milestone plan in [DESIGN.md](../DESIGN.md).

Suggested order for the first later items, from the second Opus review:

1. Stacked plots (Igor Pro 9.03, II-324 to II-325).
2. Curve fitting over the cursor range, in Julia or Python.
3. Date and time axes. Igor and JMP both have them (Igor Pro 9.03, II-315; JMP help, *Customize Axes*).
4. Copy and paste with spreadsheets. Copy-out comes first.
5. Data filter, and the rows panel with counts.
6. Autosave.

## Plots

- Category and bar plots, including stacked bars.
- Image color tables, log color mapping, and color scales.
- Stacked plots, waterfall plots, and inset plots.
- Box plots and violin plots.
- Error shading and error ellipses.
- Trace color, marker size, or marker driven by a third wave, and a JMP-style row legend.
- Per-point custom appearance.
- JMP Graph Builder overlay: groups drawn together on one plot. Wrap: the same plot repeated in small panels. JMP distinguishes these (JMP 18.2 help, *Graph Zones*).
- Contour plots, heat maps, and a scatter-plot matrix.
- Complex plots, Smith charts, and polar plots.
- 3-D graphics.
- Cursors on images, with a z value (Igor Pro 9.03, II-320).

## Axes

- Free axes placed anywhere on the plot.
- Mirror axes, or extra axes, with a different unit, for example wavelength on the bottom and wavenumber on the top.
- Split axes, meaning axis breaks.
- Date and time axes.
- User tick labels and tick positions taken from waves.
- An automatic SI prefix inside the axis label. The first pass already shows one shared ×10^n at the axis end. A label prefix must respect the strict SI prefix rules in [data-model.md](data-model.md).
- Reference lines.
- Equal-unit scaling, so one x unit equals one y unit (Igor Pro 9.03, II-289, Plan mode).

## Annotation

- Text boxes anchored inside or outside the plot area.
- Drawing layers, and drawing in axis coordinates, beyond the small first-pass annotation set.
- Pinned hover labels.
- Full LaTeX math in labels. Step D already draws superscript, subscript, Greek, and a ×10^n axis factor.

## Tables

- Copy and paste with spreadsheets. Copy-out first.
- Find and replace.
- Column formats.
- Dimension labels in tables.
- A rows panel with counts of selected, excluded, hidden, and labeled rows.
- Invert the selection.
- Save the selection to a column.
- A subset table built from the selected rows.
- A linked subset view.
- Save and restore a set of row states (JMP help, *Store Information in Row State Columns*).

## Data model

- Dimension labels.
- Date and time waves, complex waves, and integer waves. A simple UTF-8 text column is in the first pass.
- `float32` waves.
- Structured key=value data in wave notes.
- JMP column properties: value labels, value order, units, notes, and formulas.
- Modeling types: continuous, nominal, and ordinal.
- Linking tables by a key column, as a virtual join. The first pass uses a key match only to propagate selection.

## Files

- Experiment templates.
- Autosave and recovery.
- Browse another experiment's data.
- Page layouts that combine several graphs.
- Notebooks or journals.
- TIFF and EPS export.
- Other data formats, including delimited text and binary.
- Duplicate a plot, and save one plot with its data (Igor Pro 9.03, II-323, Save Graph Copy).

## Interaction

- Reusable graph styles: a saved look, stored as JSON, applied to a new graph.
- A JMP-style data filter, and a local data filter.
- Selection marker modes: faded, larger, halo, and outline.
- A brush tool.
- More cursor pairs. The first pass stores a cursor list and shows only A and B.
- Replace the wave behind a plot, or swap in another folder's data, and keep the plot's look (Igor Pro 9.03, II-284, Replace Wave).
- A Jupyter-kernel console.
- Full TeX export.

## Analysis

Glint provides the selection and the cursor range. The calculation runs in Julia or Python.

- Wave statistics.
- Histograms.
- Curve fitting, with the range set by the cursors.
- Distributions.
- Cursor extras: 1/Δx, a ratio or a dB difference, and a live refit as a cursor moves.

## Maybe

These are undecided. They are not planned work.

- Free cursors, not attached to a trace. The owner tried Igor's free cursors and does not like them. This item stays at the bottom of the roadmap.

## Deliberately not copied

- Igor's procedure and macro language, and JMP's JSL. Glint uses the user's own language.
- An embedded analysis language. Fitting stays in Julia and Python.
- Running code when a file opens. JMP can run a table script named `OnOpen` (JMP help, *Create and Save Scripts in Data Tables*). Igor rebuilds an experiment by running commands (Igor Pro 9.03, II-26).
- Igor's backslash escape codes in labels. Step D uses superscript, subscript, and Greek. Full math, when it comes, uses LaTeX.
- JMP's split table corner. Glint uses the spreadsheet corner.
- Heavy modal dialogs. In-place editing with a live preview is the default.
- Removing a cursor by dragging it off the plot. Igor removes a cursor that is dragged off (Igor Pro 9.03, II-320 and V-122). Glint clamps the cursor and removes it with a button.
- Click and hold a trace, then drag, to offset it. Igor's manual suggests Caps Lock to avoid doing this by accident (Igor Pro 9.03, II-302 and II-353).
- Ctrl+A for autoscale (Igor Pro 9.03, II-353). People expect Select All.
- Typing in a plot jumps to the command line (Igor Pro 9.03, II-277).
- Trace names that renumber themselves when a trace is removed (Igor Pro 9.03, II-283).
- Exclude that behaves differently from one window to another, or that needs a manual rerun (JMP help, *Exclude Rows in Data Tables*).
- Asking to save a macro each time a plot closes (Igor Pro 9.03, II-350).
- A per-unit size mode, where zooming changes the window size. Igor warns that this can make a graph absurdly small or large (Igor Pro 9.03, II-289).
- Five cursor pairs, cursor style functions, and multi-line crosshairs in the first pass (Igor Pro 9.03, II-319 to II-321).
