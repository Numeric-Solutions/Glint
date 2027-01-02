# Roadmap

These features are not in the first pass. Each item is one line. A source is named only where the owner named one. Items marked **TBD** are not decided.

The first pass is the milestone plan in [DESIGN.md](../DESIGN.md).

## Plots

- Category and bar plots, including stacked bars.
- Image color tables, log color mapping, and color scales.
- Stacked plots, waterfall plots, and inset plots.
- Box plots and violin plots.
- Error shading and error ellipses.
- Trace color, marker size, or marker driven by a third wave, and a JMP-style row legend.
- Per-point custom appearance.
- JMP Graph Builder-style overlay and wrap, meaning small multiples.
- Contour plots, heat maps, and a scatter-plot matrix.
- Complex plots, Smith charts, and polar plots.
- 3-D graphics.

## Axes

- Free axes placed anywhere on the plot.
- Mirror axes, or extra axes, with a different unit, for example wavelength on the bottom and wavenumber on the top.
- Split axes, meaning axis breaks.
- Date and time axes.
- User tick labels and tick positions taken from waves.
- An automatic SI prefix, or a ×10^n factor, in the axis label. This must respect the strict SI prefix rules in [data-model.md](data-model.md).
- Reference lines.

## Annotation

- Text boxes anchored inside or outside the plot area.
- Drawing layers, and drawing in axis coordinates, beyond the small first-pass annotation set.
- Pinned hover labels.

## Tables

- Copy and paste with spreadsheets.
- Find and replace.
- Column formats.
- Dimension labels in tables.
- A rows panel with counts of selected, excluded, hidden, and labeled rows.
- Invert the selection.
- Save the selection to a column.
- A subset table built from the selected rows.

## Data model

- Dimension labels.
- Text waves, date and time waves, complex waves, and integer waves.
- Structured key=value data in wave notes.
- JMP column properties: value labels, value order, units, notes, and formulas.
- Modeling types: continuous, nominal, and ordinal.
- Linking tables by a key column, as a virtual join.

## Files

- Experiment templates.
- Autosave and recovery.
- Browse another experiment's data.
- Page layouts that combine several graphs.
- Notebooks or journals.
- TIFF and EPS export.
- Other data formats, including delimited text and binary.

## Interaction

- Reusable graph styles: a saved look, stored as JSON, applied to a new graph.
- A JMP-style data filter, and a local data filter.
- Selection marker modes: faded, larger, halo, and outline.
- A brush tool.
- Label rows with column values, beyond the first-pass labeled state.
- A Jupyter-kernel console.
- Full TeX export.

## Analysis

Glint provides the selection and the cursor range. The calculation runs in Julia or Python.

- Wave statistics.
- Histograms.
- Curve fitting, with the range set by the cursors.
- Distributions.

## Deliberately not copied

- Igor's procedure and macro language, and JMP's JSL. Glint uses the user's own language.
- Running code when a file opens.
- Igor's backslash escape codes in labels. Glint uses LaTeX math instead.
- JMP's split table corner. Glint uses the spreadsheet corner.
- Heavy modal dialogs. In-place editing with a live preview is the default.
