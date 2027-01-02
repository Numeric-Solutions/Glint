# Speed, decimation, and benchmarks

This file is the detailed speed spec. The overview is in [DESIGN.md](../DESIGN.md). Items marked **TBD** are not decided.

Speed is priority 1. A requirement, not a hope.

## Rules

- Do not draw more than the screen can resolve. A monitor has a fixed number of pixels. Drawing a million points into one pixel column cannot show more than that column can display.
- When there are few points, draw every point. The owner wants all data points plotted, as Igor does, and he said that makes a huge difference.
- When there are many points on a line or a dense trace, reduce the drawing with **M4** (defined below). The reduced drawing must keep the first sample, the last sample, the minimum, and the maximum of each continuous run in each pixel column, in sample order.
- Huge data keeps cached summaries, so pan and zoom do not rescan the whole array every frame. Cache memory has a budget. The budget number is **TBD**.
- Interactions that the user is doing right now (pan, zoom, hover, selection) run on the GUI thread and must stay inside the frame budget. Heavy work (loading a large file, rebuilding a cache) must not freeze that thread.
- Hover, lasso, cursor readout, and statistics always use the original samples. They do not use the reduced drawing.
- Selected points are drawn individually up to a limit. Above that limit, the selected points are reduced with M4, drawn in the selected style. The limit is **TBD**.

## M4, in plain language

M4 is a way to draw a long line without sending every sample to the GPU.

Take one vertical strip of the plot, one pixel wide. For each **continuous run** of samples whose x positions fall in that strip, keep four samples, in the order they appear in the data:

1. the first sample of the run
2. the sample with the smallest y
3. the sample with the largest y
4. the last sample of the run

Draw those kept samples in sample order. A run is continuous until one of these breaks it:

- a gap, including a missing value written as NaN, when the trace is set to break the line at gaps
- a hidden row, when the trace is set to break the line at gaps
- a lost live sample
- a style change (color, line, or marker)
- a zero or negative sample on a log axis

A style change ends a run. It does not by itself mean the line is broken.

A trace may instead connect across NaN, missing values, or hidden rows, following the same gap setting. Lost samples are never bridged. The M4 rule for connecting across NaN is **TBD**. See [plots](plots.md).

A loop can leave a pixel column and later return to it. Each visit is reduced separately.

M4 for a line is the rule above. Other display modes need their own reduction, decided before step C is called done:

- Error bars: keep the lowest bar end and the highest bar end in each column.
- Sticks and bars: keep the samples that set the visible extent of the stick or bar in that column.
- Fills: keep the samples that set the filled band in that column.
- Dense markers: reduce with the density rule, or draw the markers that the column can show. The marker rule is **TBD**.

Unsorted x cannot use the same zoom cache as sorted x. The fallback is a direct scan of the visible samples. That fallback is benchmarked.

M4 tests compare the reduced drawing with the full drawing at fractional pans, on log axes, and at export sizes. The tests include a loop that revisits a column, and a flat trace with one large error bar.

When a column holds few enough points that reducing them would drop a visible sample, draw those points. Do not invent a summary.

Bins are anchored to the data, not to the current pixel grid of the window. Panning then moves the same bins with the data. If bins were recomputed from the window pixels on every pan, the line would shimmer.

Bins follow the axis scale type. On a linear axis, a bin is a strip of the linear coordinate. On a log axis, a bin is a strip of the log-mapped coordinate, because that is what a pixel column shows. Pan and zoom use the same mapping. See [plots](plots.md).

Bins anchored to the data do not line up exactly with the window's pixel columns. Bins stay no wider than one pixel. The test tolerance includes that mismatch.

A full-data reference path stays in the tests: draw every point, and compare the M4 picture against that reference with a stated tolerance. The tolerance is **TBD**. The cache-memory limit is also **TBD**, and it is set before a speed claim is accepted.

Re-decimate at the target resolution for 2× and 4× raster export, and for vector export. Do not reuse the screen-reduced data. A 2× export has twice as many pixel columns, so it needs a finer reduction.

Cached levels: for a long wave, also store M4 summaries at coarser steps. Zoomed out, the renderer reads a coarse level. Zoomed in, it reads a finer level or the raw samples. Building those summaries is a one-time or incremental cost, not a per-frame cost. How coarse the levels are is **TBD**.

Earlier drafts said that min/max per pixel column is pixel-identical to drawing every point. That claim is withdrawn. Min and max alone can drop the first and last sample of a run, and they can join across a gap. M4 is the rule.

## Scatter

Scatter plots are different. Two points can share a column and still both need to be seen, if they are far apart in y and the marker matters.

Markers are drawn with **GPU instancing**: one marker shape is sent to the GPU once, and the GPU draws it at many positions. Drawing each marker as a separate filled circle is too slow for a large scatter. One design review (Claude Opus 5.6) measured, on the XPS desktop, about 27 ms per frame for 100,000 NanoVG circle fills, and about 4 ms per frame for 24 decimated line traces. Those figures are that review's measurements of throwaway drawing, not measurements of Glint. Glint does not exist yet. They are a reason to instance markers, not a Glint budget.

The owner accepted a density view for scatter when zoomed out. Zooming in returns to drawing every point. The density view is indicated clearly, so the user can see that the picture is a density and not every marker. Switching between density and markers uses **hysteresis**: the count that turns density on is higher than the count that turns it off, so a small zoom does not flicker between the two. The exact counts are **TBD**. That rule needs a visual test, not only a speed test.

## Proposed budgets

These numbers are proposals. The owner named the only official benchmark machine. He did not separately confirm each number. They are not measurements of Glint, and they are not measurements of Igor, JMP, or Makie.

A **benchmark** is a small program that times one operation.

The only official benchmark machine is the owner's XPS desktop: i9-14900K, RTX 4070, Linux Mint. Speed iterations are tested there. Absolute budgets, once accepted, are judged on that machine. If it is used as a self-hosted runner, it runs only on manual trigger or on trusted branches, never on fork pull requests.

GitHub-hosted CI runs correctness tests. It may also run relative timing, comparing a change with the base commit. That timing is non-blocking: it does not fail the pull request. GitHub machines are not the XPS desktop, and they are not used to accept or reject a speed budget.

| Budget | Proposed limit | How it is measured |
| --- | --- | --- |
| Cold start to first plot | 300 ms | Until step G, start the viewer with a built-in test plot of about 1 000 points and one trace. After step G, the same test may also open a saved plot. Stop the clock at the first frame that contains the plot, and also record the time to first input. "Cold" means the process was not already running. OS file cache may be warm; the benchmark records that. Record which graphics API actually ran. |
| Warm interaction frame | 8 ms of Glint work, and the frame still presented within 16.7 ms | Pan or zoom a plot of 8 traces × 1 000 000 points on a 1920×1080 plot area. Time the data prep plus draw submission. 16.7 ms is one frame at 60 Hz. |
| Same, heavier overlay | 16 ms of Glint work | 24 traces × 1 000 000 points, same area, pan and zoom. |
| Hover | 4 ms | Move the pointer; find the nearest point or trace and update the readout. |
| Linked selection | 16 ms | Lasso 10 000 points out of 1 000 000 searched; update selection and refresh every open view of that data (two plots and one table, in the benchmark). |
| Live append | 1 000 000 samples/s sustained, plot still interactive | The benchmark states whether the samples arrive inside one process or over the socket. Those are separate measurements. Count lost samples. The budget is zero lost samples at that rate on the reference machine, while the consumer keeps up. Finite storage cannot promise that under an unlimited stall. See [live data](live-data.md). |
| Export, 4× PNG | **TBD** | Export a stated plot at 4×. Record time and peak memory. |
| Export, PDF | **TBD** | Export the same plot as PDF. Record time and peak memory. |
| Copy to clipboard | **TBD** | Copy the same plot. Record time and peak memory. |
| Live plot update | same frame budget as warm interaction | While appending, pan and zoom still meet the frame budget. |
| Fresh viewer start | **TBD** | Time from launching the viewer to a ready window, with no plot yet. Separate from the first plot. |
| First Julia or Python call | **TBD** | Time of the first `plot(y)` from a fresh language process, including starting or attaching to the viewer. Separate from a later call. |

"Cold start" includes process start, loading the libraries Glint needs, and the first plot. It does not include installing Glint.

If a budget measured on the XPS desktop is missed, the fix is faster code or an explicit owner decision to change the budget. Weakening the benchmark is not a fix.

## How a benchmark is specified

Each official benchmark states:

- the dataset: point count, trace count, whether x is uniform, and how many samples were searched
- the gesture: pan, zoom, hover, lasso, select all, cursor drag, cell edit during pan, or start
- the cache state
- which graphics API actually ran
- the percentiles reported: median, 95th, 99th, and maximum
- missed frames
- peak memory
- CPU time, GPU time, and presentation time, reported separately

A single average is not enough. A pan that is usually fast and occasionally stalls is a failed interaction.

## What "feel instant" means in the code

- Startup does not compile shaders or scan fonts on the first interaction if that work can be done once, earlier, or cached. Exact startup tactics are **TBD** after experiment A and the first viewer exist and can be timed.
- Pan and zoom change a transform. They do not rebuild the wave.
- Decimation and cache lookup are proportional to the visible columns and the chosen cache level, not to a full redraw of every sample when the wave is huge.
- Prefer docked plots in one window. Several OpenGL windows can divide the frame rate. Experiment A, or a later benchmark, measures that.
- Coordinates sent to the GPU are 32-bit floats. Large timestamps, or GHz values with Hz steps, lose precision if the raw number is converted directly. Subtract the axis origin in 64-bit first, then convert the difference to 32-bit.
- Autoscale while live data arrives is **TBD**. The second Opus review notes that Igor turns autoscaling off in its live mode (Igor Pro 9.03, II-348). Glint's rule is not decided.
- Avoid miter joins on noisy data. A miter join extends the corner of a thick line, and on a noisy trace that extension can look like a false peak. Use a join that does not stick out past the data. The exact join is **TBD**.
