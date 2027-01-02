# Glint

Glint is a planned open-source plotting toolkit: extremely fast, publication-quality, interactive plots, plus a few small tools. It is written in C++20. The planned screen path is Glint's own renderer interface, with a GPU backend, hosted in a Qt 6.12 Widgets window on Linux first. A plain C API lets Julia, Python, and other languages call it. Julia and Python are equally primary. Plot windows live in the viewer; other languages send commands over a live local connection.

The priorities are lightning-fast startup and interaction, a natural user experience everywhere, and enough flexibility for a wide range of applications.

**Status: design stage.** No library code yet. The overview is in [DESIGN.md](DESIGN.md). Detailed specs are in [`docs/`](docs/):

- [Speed, M4 reduction, and benchmarks](docs/speed.md)
- [Data model, selection, and units](docs/data-model.md)
- [Rendering, text, math, and export](docs/rendering.md)
- [C API, live connection, files, and commands](docs/interop.md)
- [Interaction and the table window](docs/interaction.md)
- [Plots, axes, traces, and labels](docs/plots.md)
- [Cursors A and B](docs/cursors.md)
- [Real-time data](docs/live-data.md)
- [Roadmap](docs/ROADMAP.md)

License: Glint's own code is [MIT](LICENSE). Copyright (c) 2027 Numeric Solutions LLC. Bundled fonts may ship under their own open font licenses, with notices.

Glint is developed independently. It does not copy or port code from NanoVNA-Saver or nanovna-saver-cpp.
