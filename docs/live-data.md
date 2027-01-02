# Real-time data

This file is the detailed live-data spec. The overview is in [DESIGN.md](../DESIGN.md). Items marked **TBD** are not decided.

The owner wants real-time plotting, as in DAQ-style acquisition.

A **ring buffer** here is a fixed pool of blocks used in a loop. New blocks are published as acquisition proceeds. When no free block remains, the acquisition side cannot store more samples until a block is released.

Plan:

- The acquisition side publishes complete, numbered blocks from a preallocated pool.
- Samples are numbered across blocks, so a sample keeps its absolute number when blocks are reused.
- A block is reused only after the reader has released it.
- The reader never sees a half-written block.
- Only complete updates are published. A redraw request may be merged. Data is not merged away.
- Queued bytes have a bound. The bound is **TBD**.
- Lost samples are counted explicitly. The count is visible to the user and to the API.
- Time is preserved through a loss. The line breaks at the lost samples, so the gap can be seen.
- When the queue is full, the design either slows the sender or reports the loss. Which of those happens, and when, is **TBD**. The choice is written down before the live milestone is called done.
- Finite storage cannot promise lossless acquisition if the reader stalls without limit. The design says so, and the lost-sample count makes a stall visible.
- The buffer stores raw samples. M4 reduction for the live window is done on the read side.
- Tests cover a stalled reader, an interrupted transfer, and a slow export while acquisition continues.
- The synchronization between the acquisition thread and the plot thread must be checked. A ThreadSanitizer job is added later. ThreadSanitizer is a tool that reports data races.
- Autoscale while live data arrives is **TBD**. See [speed](speed.md).

This milestone comes after a static XY plot can already pan and zoom inside the frame budget. A live plot that cannot pan quickly is not useful.

The live-append budget in [speed](speed.md) assumes the reader keeps up, on the XPS desktop, at the stated sample rate. A missed budget is fixed in the code, or the owner changes the budget.
