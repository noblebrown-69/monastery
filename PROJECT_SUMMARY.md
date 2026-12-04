# Monastery — Project Summary

**Version:** 2.1.0 · **Last updated:** December 4, 2026

## What it is

A lean, portable Qt6/C++ word processor for prose and office documents. A `QWebEngineView` hosts an embedded `contenteditable` page (`editor.html`, compiled in via `resources.qrc`). It ships as a single AppImage that lives in Dropbox. Markdown, plain text and code belong in Techo, not here.

## Current state (2.1.0)

- **Formats:** HTML (native), DOCX read/write (`DocumentIo`), Markdown/TXT source view. All saves are atomic (temp file, fsync, rename, directory fsync), preserve symlinks and permissions, and refuse read-only targets.
- **Editing:** B/I/U/strike, fonts and sizes, lists, checklists, alignment, page break, Normal/H1–H3 styles (per-block; skips lists and tables), tables with row/column ops and a colspan-aware grid, Find & Replace (cross-node and cross-paragraph text map, nbsp-aware, whitespace-safe).
- **Undo:** one snapshot timeline in `editor.html` (`_undoStates`/`_undoIdx`) for typing runs, commands, Replace All, styles and table ops. It is capped at 50 states / 16 MB, and the caret is restored on undo and redo. Context-menu and Edit-menu Undo/Redo go through `execCommand('undo'|'redo')`.
- **Safety:** empty-HTML clobber guard, sidecar autosave for named docs, `Docs/Monastery_AutoSave.html` with restore prompt for untitled work, dirty tracking through a revision counter (`bumpRevision`).
- **Themes:** Leather, WordPerfect 5.1, Matrix, IBM Amber, BushidOS Neon (follows the BushidOS GTK theme by default).
- **Print:** Letter PDF, ink on white, optional CUPS/`lp`.

## Key files

- `MonasteryFrame.cpp/.h` — window, menus, actions, Find/Replace bar, autosave, listen/self-test/bench modes
- `MonasteryEditor.cpp/.h` — WebEngine wrapper, JS bridge, context menu
- `editor.html` — the page: editing, undo timeline, find/replace, tables, styles
- `DocumentIo.cpp/.h` — HTML/DOCX/MD I/O and atomic writes
- `Theme.cpp/.h` — theme palettes
- `build-appimage.sh`, `install-appimage.sh` — package and install (with dated backup)
- `tests/run-tests.sh`, `tests/bench-perf.sh`, `tests/check-async-captures.sh`

## Build, test, ship

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && ninja -C build
./tests/run-tests.sh ./build/Monastery
./build-appimage.sh && ./tests/run-tests.sh ./Monastery.AppImage
./install-appimage.sh
```

`AppDir/` is a build product (ignored, not tracked). Tests run on a private virtual display through `ODA_ARC_RUN` and never touch the real `Docs/`.

## Known limits / next

- On very large manuscripts the 16 MB undo cap leaves only a few undo steps (about 1 at 3 MB of HTML), and each keystroke re-serializes the document.
- Replace All on tens of thousands of matches in multi-MB documents takes seconds.
- Checkbox toggles are not their own undo steps.
- Shoin and Quire share this editor; the port is tracked separately.

## Philosophy

Minimal, fast, old-school C++. A calm page. One portable binary. Never lose a writer's words.
