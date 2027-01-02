# Interaction and the table window

This file is the detailed interaction spec. The overview is in [DESIGN.md](../DESIGN.md). Cursor movement is in [cursors.md](cursors.md). Items marked **TBD** are not decided.

JMP-style interaction, as the owner described it, with desktop conventions where they differ:

- Rectangle select and lasso select on a plot. A plain left-drag makes a rectangle. Lasso is a separate tool. JMP uses a rectangle for a plain drag, and a lasso as its own tool (JMP help, *Example of Graph Builder*; *Select an Irregularly Shaped Area*). Hidden points cannot be picked or lassoed.
- Legend selection: click a legend item. What that click selects is in [data model](data-model.md).
- Linked brushing follows the selection rules in [data model](data-model.md). An unrelated plot is left alone.
- A data-table viewer and editor, as a window inside the viewer. The first table milestone is: view the data, select rows, edit a cell, and see selection linked to plots. A richer table (formulas, column roles, and so on) is **TBD**.

In-place editing with a live preview is the default. Blocking modal dialogs are avoided.

## Pointer and keys

- The wheel zooms at the pointer.
- The wheel over an axis zooms that axis only. The position along the axis sets which end stays fixed. Igor scales one axis with the wheel over that axis (Igor Pro 9.03, II-286).
- A drag on an axis zooms that axis only.
- Space+drag, or middle-drag, pans.
- Left-drag selects, with a rectangle.
- A finished selection rectangle also offers **Zoom to box**, **X only**, and **Y only**. A zoom toolbar mode makes a drag zoom instead of select. Igor uses the drag rectangle as a zoom tool, with expand, horizontal expand, and vertical expand (Igor Pro 9.03, II-285).
- Double-click on empty space autoscales. The first click of that double-click does not clear the selection. The selection is restored when the second click arrives.
- Toolbar modes cover trackpads, which have no middle button and no easy Space+drag.
- The first Escape cancels the current gesture, including a cursor drag and a cell edit. The next Escape clears the selection.
- Clicking empty space clears the selection.
- Alt is not used for subtract. On Linux, window managers often use Alt+drag to move a window.
- Ctrl+A is not autoscale. People expect Select All. The autoscale key is **TBD**.
- Arrow keys move cursors when a plot has focus. They move the current cell when the table has focus.
- Zoom is undoable. One wheel burst is one undo step. Igor can undo a zoom (Igor Pro 9.03, II-285).

Hit order, from first to last: cursor, tag, legend, axis, trace, then empty plot.

Selection modifiers are in [data model](data-model.md): replace by default, Shift adds, Ctrl or Cmd toggles.

## Right-click menus

Right-click menus exist for a trace, an axis, a plot, and a table row. Igor and JMP both use right-click menus (Igor Pro 9.03, II-352; JMP help, *Right-Click Menus in Graph Builder*).

The row menu includes Hide, Exclude, Show all, and Clear row states. The plot menu includes Put cursor A here, Put cursor B here, and Show cursors.

## Cursors

Cursors A and B are first-class. The full spec is in [cursors](cursors.md).

- Show cursors opens the readout, with A and B docked.
- A cursor drag takes priority over selection.
- Dragging off the plot clamps the cursor. Remove is a button.
- The readout panel stays with the plot. It is not a blocking dialog.

## Legends

- A click selects the legend item.
- A drag moves the legend. A small drag threshold keeps a click from becoming a move. The threshold is **TBD**.
- A double-click configures the legend, and does not leave a stray selection behind.
- The legend symbol shows that trace's current line and marker style, and updates when the style changes.
- **Compound legends:** color represents one table column, marker represents another. The owner coined that name for a JMP feature he found very useful. The mapping rules are in [plots](plots.md).

## Table corner

**Owner decision.** The table corner follows the standard spreadsheet convention.

- Clicking the corner selects all.
- Clicking empty space clears the selection.
- Escape follows the two-press rule above: the first press cancels a gesture, and the next press clears the selection.

The purpose of column selection is **TBD**. The working guess is that it feeds context actions, such as plotting or hiding the selected columns.

## Muting

The default mute style is in [data model](data-model.md). It is a default to try: blend unselected colors about 70% toward the background at unchanged opacity; draw selected points last, with a contrasting outline and markers about 15% larger; show selected and hidden counts. The hidden count is clickable, and shows the hidden rows. The style is configurable.

## Axes and the drawing layer

The axis settings are listed in [plots](plots.md). The axis model stores them from the start. The first XY milestone needs pan, zoom, linear and log scale, and readable automatic ticks. The full axis dialog comes after the export dialog.

The first-pass annotation layer is lines, arrows, boxes, and text. Each object is anchored in axis coordinates, relative coordinates, or absolute coordinates. Exact default styles are **TBD**. A fuller drawing layer is on the [roadmap](ROADMAP.md).
