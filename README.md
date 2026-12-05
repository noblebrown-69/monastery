# Monastery

A calm, portable word processor for Linux and Windows. One AppImage (Linux) or one portable folder (Windows). No install. Drop it in Dropbox and write.

Qt6 + C++ with a Chromium (Qt WebEngine) page. The default page is a sheet of parchment on a leather desk; four other skins live under **Theme**.

![Monastery](https://github.com/noblebrown-69/monastery/raw/main/screenshot2.0.png)

## What's new in 2.1.3

- **Windows build** — Monastery now runs on Windows 10/11 (x64) as a portable folder: unzip `Monastery-2.1.3-windows-x86_64.zip` anywhere (Dropbox works) and run `Monastery.exe`. No installer, no admin rights, the VC++ runtime is included. `Docs/` lives next to the `.exe`, just as it lives next to the AppImage on Linux.
- **Windows printing** uses the standard Windows print dialog and prints straight to the chosen printer; Linux keeps its CUPS/`lp` path unchanged.
- **Windows-safe saves** — DOCX saves are flushed to disk and swapped in with an atomic NTFS replace; HTML/Markdown saves use the same atomic temp-file save as on Linux.
- Build it yourself with `build-windows.cmd` (portable MSVC 2022, Qt 6.4.2, vcpkg for zlib/minizip/hunspell).

## What's new in 2.1.2

- **A checkbox tick is its own undo step** — tick a checklist item and undo (or redo) puts it back exactly, even if you did not type anything afterwards.
- **Toolbar and menu edits undo exactly, and cost almost nothing on big books** — bold, italic, font size, font family and similar commands are recorded lazily, like typing. Font size and font family used to take two undo steps and did not undo byte-for-byte; each is now one exact step.
- **Select All no longer stalls on big books** — finding the blocks a selection touches now scales with the number of top-level paragraphs, not the whole document (it took seconds at 3 MB).
- **Self-test no longer crashes at shutdown** — the `--self-test` watchdog now matches the test runner's 90 s limit, and a late script result after the window starts closing is ignored. `tests/run-tests.sh` has a regression check.

## What's new in 2.1.1

- **Deep undo on big books** — undo now stores only what changed in each step, so a 3 MB manuscript keeps up to 200 steps (it used to keep two). Memory stays bounded.
- **Fast typing on big books** — keystrokes no longer copy the whole document; typing in a 3 MB book costs about what the browser itself needs (~2–4 ms per key, was ~12–24 ms).
- **Fast Replace All** — one pass and one undo step; 33,000 replacements in a 3 MB book take about half a second (was 7–8 s).
- `Monastery --version` prints the version and exits.

## What's new in 2.1

- **Find & Replace** — Ctrl+F / Ctrl+H, Match Case, Replace and Replace All. Finds across bold/italic runs, non-breaking spaces and paragraph breaks. Replace All on thousands of matches is one undo step, and whitespace-only searches never eat paragraph breaks.
- **Tables** — Table → Insert Table (rows × columns, optional header), add/delete rows and columns, Delete Table. Handles merged cells, keeps cell checklists and table styling, and every operation undoes in one step. Tables print ink on white.
- **Paragraph styles** — Normal, Heading 1–3 from the toolbar combo, the Style menu or Ctrl+Alt+0…3. Styling a selection styles each paragraph on its own and leaves lists and tables alone.
- **Unified undo/redo** — typing, formatting, Replace All, styles and table edits share one history. Undo and redo put the caret back where it was. The right-click menu's Undo/Redo use the same history.
- **Faster** — revision-gated polling, a zero-reflow word count, lower-RAM WebEngine defaults, and a headless `--convert` mode.
- **Atomic, safer saves** — HTML, DOCX and Markdown are written to a temp file, fsynced and renamed into place. Symlinks and file permissions are preserved, read-only files are refused rather than overwritten, and a failed save never touches the original.
- **BushidOS Neon theme** — the BushidOS desktop palette, with *Follow BushidOS theme* (on by default) and a manual override.
- **Test suite** — `tests/run-tests.sh` (round-trip, atomic-save safety, autosave restore, a live WebEngine self-test, PDF ink check) and `tests/bench-perf.sh`.

## Everything else

- **Parchment page** — 8.5 × 11 in editor, gold selection, leather chrome
- **Themes** — Leather (default), WordPerfect 5.1, Matrix, IBM Amber, BushidOS Neon. Frame, menus, icons and page switch together. The last theme is remembered.
- **Writer-safe files** — Save and autosave will not write empty HTML over a manuscript. Named documents autosave to a sidecar `*_autosave.html`. Untitled work goes to `Docs/Monastery_AutoSave.html` and offers restore on launch.
- **Dirty documents** — the title bar shows the filename and a `*`. Close, New, Open and File → Exit ask if the buffer changed.
- **Focus** — F11 hides the menu, toolbar and status bar.
- **PDF** — Letter, real inch margins, black type on white. The desk and parchment stay on screen, not in the export.
- Narrow margins, live word count, B/I/U/strike, lists, checklists, alignment, page break, spell check (bundled `en-US`)
- **Portable AppImage** — Qt6, WebEngine and Hunspell dictionaries are inside. No system Qt required.

## Files

Monastery opens and saves **HTML** (native) and **Word `.docx`**. It can also open `.md`, `.markdown` and `.txt` as a plain source view.

Markdown, plain text and code belong in **手帳 Techo**, the BushidOS text editor. Techo is the desktop default for Markdown; Monastery does not try to replace it.

## Download

Get the AppImage from [Releases](https://github.com/noblebrown-69/monastery/releases).

```bash
chmod +x Monastery.AppImage
./Monastery.AppImage
```

Works on recent x86_64 Linux (glibc new enough for Ubuntu 24.04 builds). Very old distros will not run it.

Docs and autosaves land in a `Docs/` folder next to the AppImage.

## Build from source

```bash
sudo apt install -y cmake ninja-build g++ \
  qt6-base-dev qt6-webengine-dev libhunspell-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja -C build
./build/Monastery
```

If Qt 6 WebEngine is a private build under `~/.local/opt/qt6-webengine`, CMake picks it up automatically. A fresh configure may need `LD_LIBRARY_PATH=$HOME/.local/opt/qt6-webengine/usr/lib/x86_64-linux-gnu` so Qt's `qmlimportscanner` can load.

AppImage (uses the binary you just built; does not wipe `build/`):

```bash
./build-appimage.sh          # writes ./Monastery.AppImage
./install-appimage.sh        # copies it into place, keeping a dated backup
```

## Tests

```bash
./tests/run-tests.sh ./build/Monastery        # or ./Monastery.AppImage
./tests/bench-perf.sh ./build/Monastery
```

Both run on a private, isolated virtual display and a temporary Docs directory, so they never touch your screen or your manuscripts. `ODA_ARC_RUN` selects the GPU wrapper.

Headless health checks: `Monastery --convert in.html out.docx` and `Monastery --listen file.html` both print `version:` and `health:` lines.

## Theme notes

| Theme | Screen | Type |
| --- | --- | --- |
| Leather | Parchment sheet on leather | Georgia / Noto Serif |
| WordPerfect 5.1 | IBM text-mode blue `#0000AA`, grey menu | White on blue |
| Matrix | Black | `#00FF41` |
| IBM Amber | Black | P3 phosphor `#FFB000` |
| BushidOS Neon | Flat dark page, BushidOS palette | Matches the BushidOS desktop |

PDF export is always ink on white, regardless of theme.

(icons: pictranoosa and Freepik via flaticon.com)
