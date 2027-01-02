# C API, live connection, files, and commands

This file is the detailed interop spec. The overview is in [DESIGN.md](../DESIGN.md). Items marked **TBD** are not decided.

## One catalog of actions

GUI actions, the API, the live protocol, and the command line all go through one catalog of commands. A command is a named action with arguments, such as setting the x limits of a plot.

That catalog gives two things:

- A recorded history. The viewer can show the equivalent command for each GUI action. Example spelling, not yet fixed: `glint.set_xlim(p, 0, 5)`. The history language is **TBD**. The working guess is that Julia and Python history use the same commands the API already exposes.
- Undo and redo. Each command that changes state can be undone, within a limit that is **TBD**. One completed gesture is one undo entry. A wheel-zoom burst is one entry. Undo cannot unsave a file.

The command catalog lands with step D. The viewer command line uses the same catalog. History shown as a preview of a command is distinct from history that records a command that ran. Saved history is capped. The cap is **TBD**. Igor offers a history limit because the history can grow large (Igor Pro 9.03, II-10).

The command line in the viewer, and a later Jupyter-protocol connection, use this catalog. They do not grow a second vocabulary.

## C++ inside, C at the boundary

Inside the library, the API is C++.

At the boundary, a shared library exposes a stable plain C API. The owner put it simply: everything can speak C.

Rules for that C API:

- Opaque handles. A handle is a pointer the caller stores and passes back. The caller never sees the C++ object layout.
- Handles use retain and release. The caller that receives a handle releases it when finished. A second owner retains it.
- A version query, so a caller can check which Glint it loaded.
- Structure sizes are explicit, so a later Glint can add fields without silently misreading an older caller.
- Strings carry explicit lengths. A caller does not have to assume a terminator.
- Every C++ exception is caught at the boundary. No exception crosses into the caller.
- Errors come back as status codes, plus error text stored per thread.
- Inputs are copied by default. Zero-copy comes later, and only with a clear ownership rule: who may write, and when the memory may be freed.
- No C++ types across the boundary. No `std::string`, no references.
- The library owns memory it returns, unless the API says the caller must free it, and then it provides the matching free function.
- The ABI (the binary shape of the API) changes only with a documented version bump. Adding a function is allowed. Changing an existing function is not.

Julia calls this with `ccall`. Python calls it with `ctypes` or `cffi`. R and other languages do the same.

The first C API opens no window. It covers data folders, waves, units, tables, and selection. Objects are addressed by path. The path separator is **TBD**.

**Owner decision, 9:08 PM.** The C library also includes one small socket client: connect, send a named command, and receive a reply. Julia and Python share that client. They do not each implement the protocol. The client opens no window.

The viewer's data tree is the master copy. A wave sent from Julia or Python lives in the viewer.

Plotting from Julia and Python goes through that client to the viewer. Sending a whole table is part of step E.

## Where plot windows live

**Owner decision.** Plot windows live only in the viewer process. Julia, Python, and other languages send commands over the live connection. A C++ Qt program may embed the Glint plot widget directly.

The viewer may stay running, so a later plot appears at once.

## Live connection

**Owner decision.** The live connection and a minimal Julia and Python `plot(y)` come early, before HDF5 files.

Transport:

- A local socket. Qt `QLocalSocket` uses a Unix domain socket on Linux. A Windows named pipe comes later.
- The socket is restricted to the current user.
- The socket is always available, including over SSH forwarding.
- Shared memory is added only if measurement shows that copying dominates. One design review (Claude Opus 5.6) measured, on the XPS desktop, about 9 ms to send 80 MB over a Unix socket. That figure is that review's measurement, not a Glint measurement. It is a reason to start with the socket.

Message shape:

- A fixed header: magic, version, type, lengths, and request ID.
- A small JSON description.
- Raw binary arrays.

Behavior:

- A version handshake at connect.
- Error replies. A failed command returns an error. It does not drop the connection without a reason.
- Chunking, so a large array can be sent in pieces.
- Defined behavior when the viewer falls behind. Plot updates may merge, so the viewer draws the latest picture. Data never silently vanishes. If samples are lost, the loss is counted and reported.
- The protocol never sends pointers.
- The A-B cursor range can be read through the live connection, so Julia or Python can use it. The returned fields are in [cursors](cursors.md).
- A **cursor moved** message is reserved. Sending it can come later.
- Sending data to an existing path replaces the values and keeps the wave ID. Plots update in place.
- `plot(y)` opens a new plot by default, and reuses a plot when a plot name is given.
- Sending a whole table is part of step E.

The exact field layout inside the header and the JSON is **TBD**. The rules above are the design.

## Arrow

Apache Arrow is an optional input path for tables. It is not Glint's internal model.

- In process, the Arrow C Data Interface can hand columns to Glint.
- Over the socket, Arrow IPC may come later.
- Glint never sends pointers across the socket.

Whether the first table path needs Arrow is **TBD**. Until then, columns can be passed as plain arrays plus metadata.

## HDF5 experiment files

The owner likes that Igor can pack an experiment into one HDF5 file: data, plots, code, reports. He wants that capability. HDF5 comes after the live connection and the minimal `plot(y)`.

HDF5 is the primary file format once files are added. Later: delimited text, binary, and others as needed.

**Owner decision, 1 January 2027, 7:41 PM and 8:18 PM.** Opening an experiment file never runs code. An experiment stays one file, like an Igor packed experiment.

A Glint experiment file holds:

- Data folders, waves, and tables, including persistent IDs. Folders are HDF5 groups.
- Row states, stored with the table data: selected, hidden, excluded, labeled, marker, and color.
- The workspace layout, stored as a versioned JSON document inside the HDF5 file.
- Notes.
- Optional start-up scripts as plain text, with the language recorded.

The workspace JSON stores:

- plots, which waves they show, and trace visibility
- axes, styles, and axis ranges with each end marked automatic or fixed
- annotations, tags, and legend position
- cursors
- figure size and margins
- window sizes and positions
- docking
- table windows
- command history, capped

Restoring means Glint reads the JSON and rebuilds the workspace. It does not run code. Command history is saved so a person can read it or copy it. It is never replayed automatically.

Save writes a new file, then swaps it in. A crash during save leaves the previous file intact.

Opening disables HDF5 dynamic plugins. The reader accepts only supported built-in filters and data stored in the file. External links are refused. Reads are bounded. The bounds are **TBD**.

Wave data is loaded when it is needed. The HDF5 library is loaded only when a file is opened. Opening a file with about 5,000 waves is benchmarked. Igor's manual says its HDF5 format is considerably slower than its own format for very large numbers of waves (Igor Pro 9.03, II-16). That is Igor's statement about Igor, not a Glint measurement.

Tests cover a missing wave, an unknown JSON version, an interrupted save that leaves the previous file intact, and a round trip of IDs, row flags, cursors, and tags. A renamed wave still resolves. A new wave under an old name does not inherit a cursor.

If the layout refers to a wave that is missing, Glint shows a clear note and continues. A missing wave is not a failure of the open.

The viewer can export the layout as JSON, so a person can read or edit it by hand. Whether an edited JSON file can be imported back is **TBD**.

A start-up script is an optional extra. It runs only on an explicit user action, such as a "Run start-up script" menu item or button. Glint protects against applying the same script twice in one restore. The exact protection is **TBD**. Opening the file does not run the script. Restoring the layout does not run the script.

HDF5 is a widely used scientific file format. Its license is BSD-style and can be used from an MIT project if the notice is kept.

The on-disk schema has a version number from the first file Glint writes. The format may change before 1.0. Readers use the version number to know what they are looking at. Rules for reading an older file after the format has changed are **TBD**.

## Scripting

BYOL comes first: bring your own language. The focus is the API. Glint does not invent a new language.

Leave room for two later conveniences:

- A Jupyter-protocol connection, used to add GUI conveniences. Jupyter's protocol is a published way for a front end to talk to an existing language kernel.
- The viewer command history described above.
