# Glint

Glint is a planned open-source plotting toolkit: extremely fast, publication-quality, interactive plots, plus a few small tools. It is written in C++20. The planned screen path is Glint's own drawing layer on NanoVG, hosted in a Qt 6.12 Widgets window on Linux first. A plain C API lets Julia, Python, and other languages call it. Julia and Python are equally primary.

**Status: design stage.** No library code yet. The design, including speed budgets, the data model, owner decisions, and concepts still to settle, is in [DESIGN.md](DESIGN.md).

License: [MIT](LICENSE). Copyright (c) 2027 Numeric Solutions LLC.

Glint is developed independently. It does not copy or port code from NanoVNA-Saver or nanovna-saver-cpp.
