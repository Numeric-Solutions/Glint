# Interaction and the table window

This file is the detailed interaction spec. The overview is in [DESIGN.md](../DESIGN.md). Items marked **TBD** are not decided.

JMP-style interaction, as the owner described it, with desktop conventions where they differ:

- Lasso select and box select on a plot.
- Legend selection: click a legend item; unselected items in related views mute; if a table is open, the matching rows highlight.
- Linked brushing: a selection in one plot appears in every other open plot of the same data, and in the table. An unrelated plot is left alone.
- A data-table viewer and editor, as a window inside the viewer. The first table milestone is: view the data, select rows, edit a cell, and see selection linked to plots. A richer table (formulas, column roles, and so on) is **TBD**.

In-place editing with a live preview is the default. Blocking modal dialogs are avoided.

## Pointer and keys

- The wheel zooms at the pointer.
- Space+drag, or middle-drag, pans.
- Left-drag selects.
- Double-click on empty space autoscales.
- Toolbar modes cover trackpads, which have no middle button and no easy Space+drag.
- Escape cancels the current gesture.
- Alt is not used for subtract. On Linux, window managers often use Alt+drag to move a window.

Selection modifiers are in [data model](data-model.md): replace by default, Shift adds, Ctrl or Cmd toggles, clicking empty space clears.

## Cursors

Cursors A and B are first-class. The readout, the A-B differences, and the API range are in [plots](plots.md).

- Drag a cursor onto a trace point.
- Move the attached cursor with the keyboard. The exact keys are **TBD**.
- The readout panel stays with the plot. It is not a blocking dialog.

## Legends

- A click selects the legend item.
- A drag moves the legend. A small drag threshold keeps a click from becoming a move. The threshold is **TBD**.
- A double-click configures the legend, and does not leave a stray selection behind.
- The legend symbol shows that trace's current line and marker style, and updates when the style changes.
- **Compound legends:** color represents one table column, marker represents another. The owner coined that name for a JMP feature he found very useful.

## Table corner

**Owner decision.** The table corner follows the standard spreadsheet convention.

- Clicking the corner selects all.
- Escape, or clicking empty space, clears the selection.

The purpose of column selection is **TBD**. The working guess is that it feeds context actions, such as plotting or hiding the selected columns.

## Muting

The default mute style is in [data model](data-model.md). It is a default to try: blend unselected colors about 70% toward the background at unchanged opacity; draw selected points last, with a contrasting outline and markers about 15% larger; show selected and hidden counts. The style is configurable.

## Axes and the drawing layer

The axis settings are listed in [plots](plots.md). The axis model stores them from the start. The first XY milestone needs pan, zoom, linear and log scale, and readable automatic ticks. The full axis dialog can come in a later first-pass PR.

The first-pass annotation layer is lines, arrows, boxes, and text. Each object is anchored in axis coordinates, relative coordinates, or absolute coordinates. Exact default styles are **TBD**. A fuller drawing layer is on the [roadmap](ROADMAP.md).
