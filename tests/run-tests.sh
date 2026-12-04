#!/usr/bin/env bash
# Automated verification suite for Monastery (async capture guard, HTML<->DOCX
# round trips, atomic save error handling, autosave/crash recovery, undo/dirty
# self-test, and ink-on-white PDF print). Never touches user Docs/.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$ROOT/build/Monastery}"
ARC="/home/franklin/.local/bin/oda-arc-run"
FIXTURE="$ROOT/tests/fixtures/writer_roundtrip.html"
TMPDIR="$(mktemp -d /tmp/monastery-tests-XXXXXX)"
trap 'rm -rf "$TMPDIR"' EXIT

if [ ! -x "$BIN" ]; then
    echo "ERROR: binary not found or not executable: $BIN" >&2
    exit 1
fi

case "$BIN" in
    *.AppImage|*.appimage) ;;
    *)
        export LD_LIBRARY_PATH="$HOME/.local/opt/qt6-webengine/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
        export QTWEBENGINEPROCESS_PATH="$HOME/.local/opt/qt6-webengine/usr/lib/qt6/libexec/QtWebEngineProcess"
        export QTWEBENGINE_RESOURCES_PATH="$HOME/.local/opt/qt6-webengine/usr/share/qt6/resources"
        export QTWEBENGINE_LOCALES_PATH="$HOME/.local/opt/qt6-webengine/usr/share/qt6/translations/qtwebengine_locales"
        export QTWEBENGINE_DICTIONARIES_PATH="$ROOT/dictionaries"
        export QTWEBENGINE_DISABLE_SANDBOX=1
        ;;
esac

echo "=== [1/6] Async capture static guard ==="
"$ROOT/tests/check-async-captures.sh"

echo "=== [2/6] HTML -> DOCX -> HTML round trip ==="
DOCX="$TMPDIR/roundtrip.docx"
RT_HTML="$TMPDIR/roundtrip.html"
"$BIN" --convert "$FIXTURE" "$DOCX" | tee "$TMPDIR/conv1.log"
grep -q '^health: ok$' "$TMPDIR/conv1.log"
"$BIN" --convert "$DOCX" "$RT_HTML" | tee "$TMPDIR/conv2.log"
grep -q '^health: ok$' "$TMPDIR/conv2.log"

python3 - "$RT_HTML" "$DOCX" <<'PY'
import sys, zipfile
html = open(sys.argv[1], encoding="utf-8").read()
docx = sys.argv[2]

checks = [
    ("H1 preserved", "<h1" in html.lower() and "Chapter One: The Monastery" in html),
    ("H2 preserved", "<h2" in html.lower() and "Typography" in html),
    ("H3 preserved", "<h3" in html.lower() and "Subsection 1.1: Tasks" in html),
    ("Bold preserved", "<strong>bold emphasis</strong>" in html),
    ("Italic preserved", "<em>italic cadence</em>" in html),
    ("Bold+Italic preserved", "<strong><em>bold italic combined</em></strong>" in html),
    ("Font family preserved", "Georgia" in html),
    ("Font size preserved", "14pt" in html),
    ("Entities preserved", "2 &lt; 3 &amp;" in html),
    ("Open checklist preserved", 'class="task"' in html and "Draft chapter outline" in html),
    ("Done checklist preserved", 'class="task done"' in html and "Verify atomic save path" in html),
    ("Table preserved", "<table" in html.lower() and "Column One" in html and "OOXML" in html),
]
failed = [name for name, ok in checks if not ok]
with zipfile.ZipFile(docx, "r") as zf:
    names = set(zf.namelist())
    for req in ["[Content_Types].xml", "_rels/.rels", "word/document.xml", "word/_rels/document.xml.rels", "word/styles.xml"]:
        if req not in names:
            failed.append(f"DOCX missing {req}")
    if any(n.lower().endswith(".html") for n in names):
        failed.append("DOCX contains leftover .html")

for name, ok in checks:
    print(f"  {'PASS' if ok else 'FAIL'}: {name}")
if failed:
    print("FAILED:", failed, file=sys.stderr)
    sys.exit(1)
print("ok: HTML <-> DOCX round-trip fidelity verified")
PY

echo "=== [3/6] Atomic save error safety (read-only destination) ==="
RODIR="$TMPDIR/ro"
mkdir -p "$RODIR"
chmod 555 "$RODIR"
if "$BIN" --convert "$FIXTURE" "$RODIR/cannot_write.docx" >/dev/null 2>&1; then
    chmod 755 "$RODIR"
    echo "FAIL: expected convert to read-only directory to fail" >&2
    exit 1
fi
chmod 755 "$RODIR"
echo "ok: read-only destination fails cleanly"

echo "=== [4/6] Autosave restore (--restore-yes & --restore-no) ==="
DOCS_A="$TMPDIR/docs_yes"
mkdir -p "$DOCS_A"
echo "<p>Recovered untitled manuscript draft from autosave.</p>" > "$DOCS_A/Monastery_AutoSave.html"
MONASTERY_DOCS_DIR="$DOCS_A" timeout 25 "$ARC" "$BIN" --listen --restore-yes "$FIXTURE" > "$TMPDIR/restore_yes.log" 2>&1
grep -q '^recovery: restored$' "$TMPDIR/restore_yes.log"
grep -q '^health: ok$' "$TMPDIR/restore_yes.log"
echo "ok: --restore-yes restored untitled autosave"

DOCS_B="$TMPDIR/docs_no"
mkdir -p "$DOCS_B"
echo "<p>Stale autosave to discard.</p>" > "$DOCS_B/Monastery_AutoSave.html"
MONASTERY_DOCS_DIR="$DOCS_B" timeout 25 "$ARC" "$BIN" --listen --restore-no "$FIXTURE" > "$TMPDIR/restore_no.log" 2>&1
grep -q '^recovery: discarded$' "$TMPDIR/restore_no.log"
grep -q "opened: $FIXTURE" "$TMPDIR/restore_no.log"
grep -q '^still_running: yes$' "$TMPDIR/restore_no.log"
grep -q '^health: ok$' "$TMPDIR/restore_no.log"
if [ -f "$DOCS_B/Monastery_AutoSave.html" ]; then
    echo "FAIL: autosave was not removed after --restore-no" >&2
    exit 1
fi
echo "ok: --restore-no discarded autosave and opened argv document"

echo "=== [5/6] Live WebEngine --self-test (undo, dirty flag, never-clobber) ==="
MONASTERY_DOCS_DIR="$TMPDIR/docs_st" timeout 25 "$ARC" "$BIN" --self-test "$FIXTURE" | tee "$TMPDIR/selftest.log"
grep -q '^health: ok$' "$TMPDIR/selftest.log"
if grep -q ': FAIL$' "$TMPDIR/selftest.log"; then
    echo "FAIL: one or more selftest assertions failed" >&2
    exit 1
fi

echo "=== [6/6] Print-to-PDF check (ink on white) ==="
PDF="$TMPDIR/print_test.pdf"
MONASTERY_DOCS_DIR="$TMPDIR/docs_pdf" timeout 25 "$ARC" "$BIN" --listen --restore-no --print-to-file "$PDF" "$FIXTURE" > "$TMPDIR/pdf.log" 2>&1
grep -q '^health: ok$' "$TMPDIR/pdf.log"
grep -q '^pdf_print: success$' "$TMPDIR/pdf.log"
head -c 5 "$PDF" | grep -q '^%PDF-'
echo "ok: PDF generated ($(stat -c%s "$PDF") bytes, valid %PDF header)"

echo ""
echo "ALL 6 TEST SUITES PASSED"
