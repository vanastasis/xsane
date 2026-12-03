# XSane

A graphical SANE frontend for image acquisition
and scanner management.

## Original project

XSane was originally developed by Oliver Rauch
and is maintained by the SANE Project and its
contributors.

Upstream repository:
https://gitlab.com/sane-project/frontend/xsane

SANE Project:
https://www.sane-project.org/

This repository is an independent downstream
fork of the original XSane project.

## Downstream changes and fixes

The following changes were contributed by [vanastasis](https://github.com/vanastasis) on top of upstream commit [`24a6b79`](https://github.com/vanastasis/xsane/commit/24a6b79964233aa89d003386cbe008648a74e05a).

### GTK3 rendering and enhancement controls

- Corrected Cairo histogram backing-surface dimensions to use the actual GTK widget allocation, addressing black or stale rectangular artefacts during drawing and resizing.
- Render the complete GTK-themed histogram background before painting the backing surface, and preserve the Cairo drawing state.
- Corrected gamma, brightness and contrast slider updates to use the GTK3 `GtkRange` API for both overall and individual red, green and blue controls.

### Wayland and multi-monitor compatibility

- Avoid relying on a primary monitor being available; inspect valid monitor work areas and use fallback geometry for preview-window sizing.
- Apply minimum preview-window dimensions and add monitor-geometry diagnostics.
- Prefer the X11 backend through XWayland when running in a Wayland session, unless the user explicitly selects a GDK backend. This preserves compatibility with XSane's existing window-position save/restore mechanism. Native Wayland can still be requested with `GDK_BACKEND=wayland xsane`.

### Large-image preview memory handling

- Perform image-size calculations using `size_t` before multiplication to reduce integer-overflow errors and false out-of-memory failures with large scans.
- Validate preview dimensions and check initial allocation sizes against `SIZE_MAX`.
- Correct size calculations for preview-buffer resizing, incremental image growth, buffer initialisation and saving raw preview images.
- Add allocation-size diagnostics to assist troubleshooting.

### Runtime resources and installation

- Use the configured installation directories for SANE data, XSane documentation and translations.
- Install XPM and PNM runtime assets, including scanner/vendor/application logos and startup/calibration images, under the configured SANE data directory.
- Support staged installation using `DESTDIR` and respect the selected installation prefix.

### Scanner device settings

- Correct an inverted `realloc()` success/failure check in device-preference serialization that could incorrectly report an out-of-memory error and prevent settings from being saved.

### Preview selection and crop geometry

- Normalise selection coordinates so left/right and top/bottom boundaries remain correctly ordered.
- Switch the active drag edge when the pointer crosses the opposite edge, allowing selection and resizing in every direction, including towards the scanner origin.
- Normalise restored, preset and backend selections before applying scan geometry.
- Correct a top-right corner index and replace incorrect width calculations with height calculations in fixed-aspect-ratio resizing.

### Source changes

| File | Area |
| --- | --- |
| `src/Makefile.am` | Installation paths and runtime assets |
| `src/xsane-gamma.c` | Histogram rendering and enhancement controls |
| `src/xsane-preview.c` | Preview memory, monitor geometry and selection handling |
| `src/xsane-device-preferences.c` | Device preference persistence |
| `src/xsane.c` | Wayland/XWayland backend selection |

### Original downstream commits

- [`ff2a72d` — Fix GTK3 regressions and runtime handling](https://github.com/vanastasis/xsane/commit/ff2a72de9adc1e613af55e1a3b4c0539cae6444e)
- [`7459a15` — Fix device setting persistence and preview selection](https://github.com/vanastasis/xsane/commit/7459a15d1457fbd819a7adc99b322ad9fef59f1d)

[View the complete downstream code comparison](https://github.com/vanastasis/xsane/compare/24a6b79...7459a15).

These are downstream fixes, not an official upstream XSane release. Compatibility across all scanners and desktop environments is not implied.

## Credits

Full credit belongs to Oliver Rauch, the SANE
Project, and all original and subsequent
contributors.

Original copyright notices, documentation,
translations and Git commit history are retained.

See xsane.AUTHOR for original author information.

## Licence

GNU General Public License, version 2 or later
(GPL-2.0-or-later), subject to existing
file-specific licence notices.

See xsane.COPYING for the original licence.
