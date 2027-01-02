# Cursors A and B

This file is the first-pass cursor spec. The overview is in [DESIGN.md](../DESIGN.md). Items marked **TBD** are not decided.

The owner uses Igor-style cursors constantly. Glint treats cursors A and B as first-class. Internally, cursors are stored as a list. The first pass shows only A and B. Extra pairs are on the [roadmap](ROADMAP.md). Free cursors, which are not attached to a trace, are on the Maybe list. The owner tried Igor's free cursors and does not like them.

Igor Pro 9.03 describes attached cursors, an info panel, and cursor movement in the Graphs chapter, pages II-319 to II-321, and in the Guided Tour, pages I-49 to I-52. Glint follows the parts named below. It does not copy Igor's command language.

## Identity

A cursor stores:

- the plot
- the trace ID
- the original sample index
- the row ID, when the trace has a table

Each plot has its own A and B. Sorting a table does not move a cursor. A renamed wave still resolves, because the cursor stores the wave ID. A new wave created under an old name never inherits the cursor.

A cursor lands on a real sample. It never lands on an M4 drawing point. Hover and cursor readout use the original samples. See [speed](speed.md).

## How cursors appear

- **Show cursors** opens the readout, with A and B docked and ready to drag. Igor docks inactive cursors in the info panel (Igor Pro 9.03, II-320).
- Right-click on a plot offers **Put cursor A here** and **Put cursor B here**.

## Active state and movement

Each cursor is active or inactive. The readout shows that state. A click on the cursor's readout control toggles it. Arrow keys move the active cursors. If both are active, the arrows move both. Igor uses the same active state (Igor Pro 9.03, II-320).

- Left or Right moves one point.
- Shift+Left or Shift+Right moves ten points.
- Arrows follow sample order, including when x is unsorted.
- Arrow keys skip NaN samples and hidden rows.
- Shift-drag, and the arrow keys when both cursors are active, move the pair together. The pair stops when the first cursor reaches a limit.
- Dragging prefers the trace the cursor is already on. Other traces are searched only when the pointer is not near that trace. This matters when traces cross. Igor searches the current trace first (Igor Pro 9.03, II-320).
- The readout has a trace picker, so a cursor can be attached to a named trace.
- A point number can be typed to place a cursor. An x value may also be typed. Placement by x on unsorted data uses the same lookup rule as the wave. Ambiguous lookup is refused. See [data model](data-model.md).

A cursor drag takes priority over selection. Escape cancels a cursor drag.

Arrow keys move cursors when a plot has focus. They move cells when the table has focus. See [interaction](interaction.md).

## Appearance

- A is a circle. B is a square. Each shows its letter.
- An optional vertical hairline can be turned on.
- Dragging a cursor off the plot clamps it at the edge. It does not remove the cursor. Removal is a **Remove** button. Igor's drag-off removal is listed under "Deliberately not copied" in [ROADMAP.md](ROADMAP.md).

## Readout

The readout shows, for each attached cursor:

- the trace
- the sample index
- the raw x and y, with units
- the plotted x and y as well, when a trace scale or offset makes them differ from the raw values
- whether the cursor is active

The number of digits is configurable. The default digit count is **TBD**. Queries and copied values keep full precision.

The difference is labeled Δ = B − A. Compatible units are converted before the subtraction. Each incompatible difference is left out on its own. A compatible y difference is still shown when the x units differ.

## A-B range for Julia and Python

The range is defined before the live protocol is used for fitting.

When A and B are on the same trace, the API and the live connection return:

- the plot
- the trace
- the wave path and wave ID
- the data revision
- both endpoints, in A then B order, each with sample index, x, y, and row ID when there is a table
- a same-trace flag, true
- the ordered inclusive sample-index range, from the lower index to the upper index
- the hidden flag and the excluded flag for each sample in that range

The signed values stay in A/B order, so B − A keeps its sign. The ordered index range is what a fit should use. For a loop, that index range is not always a contiguous span on the screen. Igor's manual warns that a point range on unordered x is not a contiguous range on the graph (Igor Pro 9.03, III-197).

When A and B are on different traces, the readout still shows both readings. The same-trace flag is false. Glint does not invent a fit range. Igor refuses a cursor range when A and B are on different waves (Igor Pro 9.03, IV-163).

Tests cover swapped endpoints, coincident endpoints, one cursor absent, and the same slice read from Julia and from Python, with the index conversion stated.

## Edge cases

- **Zoomed out of view.** The cursor and the readout stay. A small arrow appears at the plot edge, and **Center on cursor** brings the view back.
- **Data replaced or shortened.** If the sample index still exists, the cursor stays there. Otherwise it moves to the last remaining point, and the readout says so.
- **Live rolling data.** The cursor follows the absolute sample number. When that sample leaves the buffer, the cursor is marked lost. It does not slide onto other data.
- **Trace removed.** The cursor docks. It is not deleted silently.
- **Hidden or invalid point.** The cursor stays attached and the readout flags the point. Arrow keys skip it.

## Export, undo, and the protocol

Cursors are left out of export by default. The export dialog has a checkbox to include them.

One drag, or one burst of arrow presses, is one undo entry.

The live protocol reserves a **cursor moved** message. Sending that message can come later. Reading the A-B range is part of the first cursor work.
