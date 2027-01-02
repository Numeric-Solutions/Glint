# Rendering, text, math, and export

This file is the detailed drawing and export spec. The overview is in [DESIGN.md](../DESIGN.md). Items marked **TBD** are not decided.

## Screen

Glint does not use Qt Canvas Painter. The owner decided to keep Glint's own code MIT, and to own the drawing layer. Movable legends and other custom features favor that anyway.

Plan:

- Glint has its own renderer interface. Layout code uses that interface. Layout does not call NanoVG, OpenGL, QRhi, or Qt painting directly.
- The interface works on whole series, marker batches, images, glyph runs, and clips. A call that only says "stroke this path" is too small for a plot of many traces.
- GPU backends stay private behind that interface.
- The first GPU backend implements the interface with a vendored NanoVG.
- Qt 6.12 is the floor. The host is Qt Widgets. Qt Quick is not the host.
- Screen drawing uses the GPU. A machine with no usable GPU will not run the screen path. That is accepted.
- Headless export and CI correctness tests need a path that does not depend on the owner's GPU. One candidate is Mesa software OpenGL. The exact CI path is **TBD**.

### OpenGL or QRhi

Which GPU host Glint uses is decided after experiment A. Experiment A is a short throwaway comparison of an OpenGL widget and a QRhi widget: startup time and frame time. See [DESIGN.md](../DESIGN.md), milestones.

Facts that the choice must weigh:

- QRhi is Qt's rendering hardware interface. It can target OpenGL, Vulkan, Metal, and Direct3D. Qt's QRhi documentation says these classes offer limited compatibility guarantees: there are no source or binary compatibility guarantees, and the API is only guaranteed to work with the Qt version the application was developed against.
- OpenGL is stable on Linux. On macOS, Apple has deprecated OpenGL.

Until experiment A reports, neither host is locked in. Whichever wins stays behind Glint's renderer interface.

Prefer docked plots in one window. Several OpenGL windows can divide the frame rate. Benchmark that.

### NanoVG

NanoVG is a small GPU vector drawing library. Its public header describes OpenGL backends, path fill and stroke, rectangular scissor clipping, and TrueType text through a glyph atlas.

The upstream README says: "This project is not actively maintained." Glint vendors a pinned copy, reviews that copy, keeps the zlib notice, and owns any patches.

Facts that matter for plots, from NanoVG's own header and from the author's public replies:

- Strokes in the public API are solid. The author has stated that NanoVG does not support drawing dashed lines. Publication plots often use dashed traces. Glint will draw dashes itself, as short segments along the path, unless a later review picks another method. That work needs a visual check.
- Clipping in the public API is a scissor rectangle, which may be transformed. Clipping to an arbitrary path is not part of that API.
- Text fill in the public API is a solid color. The header documents font size, letter spacing, alignment, and a blur used for simple effects. It does not document complex text shaping.
- NanoVG's usual backends draw with OpenGL.

nanovgXC is a fork. Its README says it is under the same permissive zlib license, and that it adds dashed strokes. Glint evaluates nanovgXC before locking the vendored copy. Whether the vendored copy is upstream NanoVG or nanovgXC is **TBD**.

NanoVG's zlib license is compatible with an MIT project if the notice is kept and altered sources are marked as altered.

## Text

**Default, revisit if needed.** Text uses HarfBuzz for shaping and FreeType for glyph outlines, behind a small Glint text interface. Glint bundles one default font. The font name is **TBD**. Text measurement lives in the shared layout code, so the screen and the export agree on how wide a label is.

HarfBuzz is under the Old MIT license. FreeType is dual-licensed. Glint uses the FreeType License, and does not take the GPL option. The FreeType License asks for a credit in the product documentation.

The owner decided that Glint code stays MIT, and that bundled fonts may ship under their own open font licenses, such as the SIL Open Font License or the GUST Font License, with notices.

Alternative, noted and not chosen: Qt `QTextLayout` and `QRawFont`, outside the core. That keeps text in the Qt host. It is harder to share with a headless export path.

The same shaped glyphs are used on screen and in export, as far as the formats allow.

## LaTeX math in labels

**Proposal.** Axis labels, legends, and annotations may contain inline LaTeX math between dollar signs. Examples: `$\omega$ (rad/s)`, `$|S_{11}|$ (dB)`.

Scope model: matplotlib's mathtext. Matplotlib documents mathtext as a subset of TeX math, written between `$...$`, with no TeX installation required. The exact command list Glint supports is **TBD**.

A literal dollar sign is written with an escape. The escape spelling is **TBD**. Invalid math shows the raw text, so a typo does not blank the label.

The math is laid out by an embedded library or a small Glint engine. That layout draws through Glint's renderer interface. A TeX installation is not required for this path.

Do not ship MicroTeX's default resource bundle. MicroTeX's README says the project is MIT, excluding fonts and XML resources under `res`. The files `res/greek/LICENSE` and `res/cyrillic/LICENSE` in NanoMichael/MicroTeX are the GNU General Public License, version 3.

Candidates, neither chosen:

- MicroTeX's `openmath` branch, with OpenType math fonts. XITS is under the SIL Open Font License. Latin Modern Math is under the GUST Font License.
- A small Glint engine using HarfBuzz math shaping and STIX Two Math. STIX Two Math is under the SIL Open Font License.

Full TeX, using an installed TeX distribution, is a possible later optional export path. It is not the default, and it is not required to use Glint.

## Export dialog

**Owner decision.** The export dialog is modeled on Igor's Save Graphics File dialog. The owner supplied a screenshot of that dialog. The Glint dialog has:

- Size: same as the window, or a custom width and height. Custom size uses inches, centimetres, or points.
- Format: PNG, JPEG, PDF, and SVG. TIFF, EPS, and GIF come later. GIF stays lowest priority.
- Color on or off.
- Resolution, for raster formats: 1×, 2×, or 4× the screen, matching Igor's "4X Screen" option, or an explicit DPI.
- File name and path, and an overwrite option.
- Buttons: Save, Copy to Clipboard, and Show command.

Show command puts the equivalent command into the command line and the history. The owner noted that Igor's "To Cmd Line" shows a command such as `SavePICT/E=-6/B=288`. Glint's command spelling is **TBD**. The command goes through the one action catalog.

Copy to Clipboard copies the plot, as raster and as vector where the platform allows. Which clipboard formats each platform accepts is **TBD**.

The dialog is non-modal where practical.

## Export files

The owner wants export to many formats. PNG is the default raster format.

Raster formats can be a picture of the plot. PDF and SVG need vector output: lines and text that stay sharp when the page is scaled.

Raster export has a resolution multiplier:

- 1×, 2×, and 4×.
- An arbitrary DPI as well.

1× means the plot's physical pixel size. The physical size is the plot size in device pixels, including the display scale. A plot also stores a figure size in inches, centimetres, or points. See [plots](plots.md). How 1× is chosen when the plot is not on screen and the size mode is "follow the window" is **TBD**.

Screen and export must produce the same look: same layout, same ticks, same fonts as far as the formats allow, same trace order, same annotations. Export re-decimates at the target resolution. See [speed](speed.md).

GIF is still images only, and lowest priority. GIF holds 256 colors, which is poor for plots. Drop GIF if it causes any difficulty.

Candidate libraries. Verify the version and the license text again before adoption. None of these is chosen yet.

| Format | Candidate | License, from the project's public license text |
| --- | --- | --- |
| PNG | libpng | PNG Reference Library License |
| JPEG | libjpeg-turbo | IJG License and Modified BSD License |
| GIF | giflib | MIT. Lowest priority. |
| PDF | libHaru, or PDF-Writer | libHaru: zlib-style. PDF-Writer: Apache License 2.0. |
| SVG | a small Glint writer | Glint's own code, MIT. |

Every export library must be license-compatible with MIT: a permissive license, or LGPL only through dynamic linking where that is unavoidable.

## How the paths share layout

Do not write the plot twice.

Shared code, with no GPU and no file-format calls:

- Axis ranges, tick positions, and tick labels.
- Text measurement and shaped glyph runs.
- Trace geometry after scale, offset, and M4 reduction at the target resolution.
- Legend contents and placement.
- Annotation positions, resolved from axis, relative, or absolute coordinates into a common page space.

That shared result is a **display list**: a plain list of drawing commands for series, marker batches, images, glyph runs, and clips. A display list is not a picture. It is the recipe.

Each backend walks the same display list:

- The screen backend turns commands into calls on Glint's renderer interface.
- The export backends turn the same commands into PDF, SVG, or a raster image, including a raster image at 2× or 4× or a chosen DPI.

A tiny SVG writer is part of the first XY milestone, to prove that the screen and the export share layout. See [DESIGN.md](../DESIGN.md).

Layout tests can run without a window: build the display list and check tick positions and geometry. Pixel comparisons of screen and export come later, with a stated tolerance, because GPU antialiasing and file rasterizers will not match bit for bit.

Dashed lines are expanded in the shared path so every backend dashes the same way.
