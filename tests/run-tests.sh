#!/usr/bin/env bash
# Automated verification suite for Monastery (async capture guard, HTML<->DOCX
# round trips, atomic save error handling & symlink/permission preservation,
# autosave/crash recovery, undo/dirty/input-event self-test, and ink-on-white
# PDF pixel verification). Runs strictly offscreen on a virtual X display
# (never on :0) and never touches user Docs/.
set -euo pipefail

if [ "${MONASTERY_TEST_PG_LEADER:-0}" != "1" ] && command -v setsid >/dev/null 2>&1; then
    export MONASTERY_TEST_PG_LEADER=1
    exec setsid -w "$0" "$@"
fi

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$ROOT/build/Monastery}"
if [ "${ODA_ARC_RUN+set}" = "set" ]; then
    ARC="$ODA_ARC_RUN"
else
    ARC="$(command -v oda-arc-run 2>/dev/null || echo "$HOME/.local/bin/oda-arc-run")"
fi
if [ -n "$ARC" ] && [ ! -x "$ARC" ]; then
    echo "ERROR: oda-arc-run not found or not executable: $ARC (set ODA_ARC_RUN to configure)" >&2
    exit 1
fi
run_gui() {
    local t="${RUN_GUI_TIMEOUT:-25}"
    if [ -n "$ARC" ]; then
        timeout "$t" "$ARC" "$@"
    else
        timeout "$t" "$@"
    fi
}

# Preflight tool checks before spawning X server or running tests
for tool in pdftotext pdftoppm python3; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "ERROR: required test dependency missing from PATH: $tool" >&2
        exit 1
    fi
done
if ! python3 -c "from PIL import Image" >/dev/null 2>&1; then
    echo "ERROR: required Python dependency missing: Pillow (PIL.Image)" >&2
    exit 1
fi

FIXTURE="$ROOT/tests/fixtures/writer_roundtrip.html"
TEST_ROOT="$(mktemp -d /tmp/monastery-tests-XXXXXX)"
WORK_TMP="$TEST_ROOT/tmp"
mkdir -p "$WORK_TMP"
export TMPDIR="$WORK_TMP"

XSERVER_PID=""
SELF_PGID="$(ps -o pgid= -p $$ 2>/dev/null | tr -d ' ' || true)"

cleanup_stale_tmp() {
    local d
    for d in /tmp/appimage_extracted_*; do
        [ -d "$d" ] || continue
        [ -O "$d" ] || continue
        if ! pgrep -f "$d" >/dev/null 2>&1; then
            rm -rf "$d" 2>/dev/null || true
        fi
    done
    rm -rf /tmp/monastery_bench_* 2>/dev/null || true
}

cleanup() {
    local rc=$?
    trap - EXIT INT TERM HUP
    if [ -n "$XSERVER_PID" ]; then
        kill -TERM "$XSERVER_PID" 2>/dev/null || true
    fi
    if [ "$SELF_PGID" = "$$" ]; then
        trap '' TERM
        kill -TERM -- -"$$" 2>/dev/null || true
    fi
    sleep 0.2
    if [ -n "$XSERVER_PID" ]; then
        kill -KILL "$XSERVER_PID" 2>/dev/null || true
    fi
    chmod -R u+w "$TEST_ROOT" 2>/dev/null || true
    rm -rf "$TEST_ROOT" 2>/dev/null || true
    cleanup_stale_tmp
    exit "$rc"
}
trap cleanup EXIT INT TERM HUP

if [ ! -x "$BIN" ]; then
    echo "ERROR: binary not found or not executable: $BIN" >&2
    exit 1
fi

pick_free_display() {
    local d
    for d in $(seq 91 125); do
        if [ ! -e "/tmp/.X${d}-lock" ] && [ ! -S "/tmp/.X11-unix/X${d}" ]; then
            echo "$d"
            return 0
        fi
    done
    return 1
}

V_DISP="$(pick_free_display)"
if command -v Xvfb >/dev/null 2>&1; then
    Xvfb ":${V_DISP}" -screen 0 1280x960x24 -nolisten tcp >/dev/null 2>&1 &
    XSERVER_PID=$!
    XSERVER_KIND="Xvfb"
elif command -v Xvnc >/dev/null 2>&1; then
    Xvnc ":${V_DISP}" -SecurityTypes None -localhost -rfbport -1 -geometry 1280x960 -depth 24 >/dev/null 2>&1 &
    XSERVER_PID=$!
    XSERVER_KIND="Xvnc"
else
    echo "ERROR: neither Xvfb nor Xvnc is installed; refusing to run on real display" >&2
    exit 1
fi

for _ in $(seq 1 40); do
    if [ -S "/tmp/.X11-unix/X${V_DISP}" ]; then
        break
    fi
    sleep 0.05
done
if ! kill -0 "$XSERVER_PID" 2>/dev/null || [ ! -S "/tmp/.X11-unix/X${V_DISP}" ]; then
    echo "ERROR: virtual X server ($XSERVER_KIND :$V_DISP) failed to start" >&2
    exit 1
fi
export DISPLAY=":${V_DISP}"
echo "display: $DISPLAY ($XSERVER_KIND, isolated offscreen)"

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
DOCX="$TEST_ROOT/roundtrip.docx"
RT_HTML="$TEST_ROOT/roundtrip.html"
"$BIN" --convert "$FIXTURE" "$DOCX" | tee "$TEST_ROOT/conv1.log"
grep -q '^health: ok$' "$TEST_ROOT/conv1.log"
"$BIN" --convert "$DOCX" "$RT_HTML" | tee "$TEST_ROOT/conv2.log"
grep -q '^health: ok$' "$TEST_ROOT/conv2.log"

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

echo "=== [3/6] Atomic save error safety, survivor guarantee, symlink & permission preservation ==="
RODIR="$TEST_ROOT/ro"
mkdir -p "$RODIR"
chmod 555 "$RODIR"
if "$BIN" --convert "$FIXTURE" "$RODIR/cannot_write.docx" >/dev/null 2>&1; then
    chmod 755 "$RODIR"
    echo "FAIL: expected convert to read-only directory to fail" >&2
    exit 1
fi
chmod 755 "$RODIR"
echo "ok: read-only destination fails cleanly"

# Verify an existing valid file survives a failed atomic save completely intact (both DOCX & HTML)
SURV_DIR="$TEST_ROOT/ro_survivor"
mkdir -p "$SURV_DIR"
ORIG_SRC="$TEST_ROOT/orig_survivor_src.html"
cat > "$ORIG_SRC" <<'EOF'
<h1>ORIGINAL_SURVIVOR_SENTINEL</h1><p>This manuscript must remain byte-for-byte identical if a later save fails.</p>
EOF
SURV_DOCX="$SURV_DIR/survive.docx"
SURV_HTML="$SURV_DIR/survive.html"
"$BIN" --convert "$ORIG_SRC" "$SURV_DOCX" >/dev/null
"$BIN" --convert "$ORIG_SRC" "$SURV_HTML" >/dev/null
SHA_DOCX_BEFORE="$(sha256sum "$SURV_DOCX" | awk '{print $1}')"
SHA_HTML_BEFORE="$(sha256sum "$SURV_HTML" | awk '{print $1}')"

chmod 555 "$SURV_DIR"
if "$BIN" --convert "$FIXTURE" "$SURV_DOCX" >/dev/null 2>&1; then
    chmod 755 "$SURV_DIR"
    echo "FAIL: expected overwrite of existing DOCX in read-only dir to fail" >&2
    exit 1
fi
if "$BIN" --convert "$FIXTURE" "$SURV_HTML" >/dev/null 2>&1; then
    chmod 755 "$SURV_DIR"
    echo "FAIL: expected overwrite of existing HTML in read-only dir to fail" >&2
    exit 1
fi
chmod 755 "$SURV_DIR"

SHA_DOCX_AFTER="$(sha256sum "$SURV_DOCX" | awk '{print $1}')"
SHA_HTML_AFTER="$(sha256sum "$SURV_HTML" | awk '{print $1}')"
if [ "$SHA_DOCX_BEFORE" != "$SHA_DOCX_AFTER" ]; then
    echo "FAIL: existing DOCX was altered during failed save!" >&2
    exit 1
fi
if [ "$SHA_HTML_BEFORE" != "$SHA_HTML_AFTER" ]; then
    echo "FAIL: existing HTML was altered during failed save!" >&2
    exit 1
fi
echo "ok: original DOCX and HTML survived failed atomic saves byte-for-byte identical"

# Verify symlinks and file permissions (0600) are preserved across atomic saves (DOCX, HTML, MD)
python3 - "$BIN" "$FIXTURE" "$TEST_ROOT" <<'PY'
import os, stat, subprocess, sys
bin_path, fixture, root = sys.argv[1], sys.argv[2], sys.argv[3]
sym_dir = os.path.join(root, "sym_perm")
os.makedirs(sym_dir, exist_ok=True)
for ext in ("docx", "html", "md"):
    real_f = os.path.join(sym_dir, f"real.{ext}")
    link_f = os.path.join(sym_dir, f"link.{ext}")
    subprocess.check_call([bin_path, "--convert", fixture, real_f], stdout=subprocess.DEVNULL)
    os.chmod(real_f, 0o600)
    os.symlink(real_f, link_f)
    subprocess.check_call([bin_path, "--convert", fixture, link_f], stdout=subprocess.DEVNULL)
    if not os.path.islink(link_f):
        raise SystemExit(f"FAIL: {ext} symlink was replaced by a regular file")
    mode = stat.S_IMODE(os.stat(real_f).st_mode)
    if mode != 0o600:
        raise SystemExit(f"FAIL: {ext} permissions changed from 0o600 to {oct(mode)}")
print("ok: symlinks and 0600 permissions preserved for DOCX, HTML, and MD")

# Verify read-only existing files (0444) in a writable directory are refused and untouched (DOCX & HTML)
ro_file_dir = os.path.join(root, "ro_file")
os.makedirs(ro_file_dir, exist_ok=True)
import hashlib
for ext in ("docx", "html"):
    ro_f = os.path.join(ro_file_dir, f"readonly.{ext}")
    subprocess.check_call([bin_path, "--convert", fixture, ro_f], stdout=subprocess.DEVNULL)
    orig_hash = hashlib.sha256(open(ro_f, "rb").read()).hexdigest()
    os.chmod(ro_f, 0o444)
    rc = subprocess.call([bin_path, "--convert", fixture, ro_f], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    os.chmod(ro_f, 0o644)
    if rc == 0:
        raise SystemExit(f"FAIL: overwriting read-only {ext} unexpectedly succeeded")
    after_hash = hashlib.sha256(open(ro_f, "rb").read()).hexdigest()
    if after_hash != orig_hash:
        raise SystemExit(f"FAIL: read-only {ext} content changed after refused overwrite")
print("ok: read-only (0444) DOCX and HTML files refused and preserved untouched")

# Verify dangling symlinks create the target and preserve the symlink (DOCX, HTML, MD),
# and circular symlinks fail cleanly without clobbering the symlink.
dang_dir = os.path.join(root, "dangling")
os.makedirs(dang_dir, exist_ok=True)
for ext in ("docx", "html", "md"):
    target_f = os.path.join(dang_dir, f"target.{ext}")
    link_f = os.path.join(dang_dir, f"link.{ext}")
    os.symlink(f"target.{ext}", link_f)
    subprocess.check_call([bin_path, "--convert", fixture, link_f], stdout=subprocess.DEVNULL)
    if not os.path.islink(link_f) or not os.path.isfile(target_f):
        raise SystemExit(f"FAIL: dangling {ext} symlink not preserved or target not created")
loop_a = os.path.join(dang_dir, "loop_a.docx")
loop_b = os.path.join(dang_dir, "loop_b.docx")
os.symlink(loop_b, loop_a)
os.symlink(loop_a, loop_b)
rc_loop = subprocess.call([bin_path, "--convert", fixture, loop_a], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
if rc_loop == 0 or not os.path.islink(loop_a):
    raise SystemExit("FAIL: circular symlink should fail cleanly without clobbering symlink")
print("ok: dangling symlinks preserved (DOCX/HTML/MD) and circular symlinks refused cleanly")
PY

echo "=== [4/6] Autosave restore (--restore-yes & --restore-no) ==="
DOCS_A="$TEST_ROOT/docs_yes"
mkdir -p "$DOCS_A"
echo "<p>Recovered untitled manuscript draft from autosave.</p>" > "$DOCS_A/Monastery_AutoSave.html"
MONASTERY_DOCS_DIR="$DOCS_A" run_gui "$BIN" --listen --restore-yes "$FIXTURE" > "$TEST_ROOT/restore_yes.log" 2>&1
grep -q '^recovery: restored$' "$TEST_ROOT/restore_yes.log"
grep -q '^health: ok$' "$TEST_ROOT/restore_yes.log"
echo "ok: --restore-yes restored untitled autosave"

DOCS_B="$TEST_ROOT/docs_no"
mkdir -p "$DOCS_B"
echo "<p>Stale autosave to discard.</p>" > "$DOCS_B/Monastery_AutoSave.html"
MONASTERY_DOCS_DIR="$DOCS_B" run_gui "$BIN" --listen --restore-no "$FIXTURE" > "$TEST_ROOT/restore_no.log" 2>&1
grep -q '^recovery: discarded$' "$TEST_ROOT/restore_no.log"
grep -q "opened: $FIXTURE" "$TEST_ROOT/restore_no.log"
grep -q '^still_running: yes$' "$TEST_ROOT/restore_no.log"
grep -q '^health: ok$' "$TEST_ROOT/restore_no.log"
if [ -f "$DOCS_B/Monastery_AutoSave.html" ]; then
    echo "FAIL: autosave was not removed after --restore-no" >&2
    exit 1
fi
echo "ok: --restore-no discarded autosave and opened argv document"

echo "=== [5/6] Live WebEngine --self-test (undo, input-event dirty, find/replace, tables, styles) ==="
MONASTERY_DOCS_DIR="$TEST_ROOT/docs_st" RUN_GUI_TIMEOUT=90 run_gui "$BIN" --self-test "$FIXTURE" | tee "$TEST_ROOT/selftest.log"
grep -q '^selftest_input_event_dirty: pass$' "$TEST_ROOT/selftest.log"
grep -q '^selftest_input_event_qt_dirty: pass$' "$TEST_ROOT/selftest.log"
grep -q '^health: ok$' "$TEST_ROOT/selftest.log"
if grep -q ': FAIL$' "$TEST_ROOT/selftest.log"; then
    echo "FAIL: one or more selftest assertions failed" >&2
    exit 1
fi

# Regression: when the watchdog ends --self-test while the page script is still running, the
# late (invalid) result callback must not crash the app (it used to segfault in updateTitleBar).
set +e
MONASTERY_WATCHDOG_MS=2500 MONASTERY_DOCS_DIR="$TEST_ROOT/docs_st2" RUN_GUI_TIMEOUT=60 run_gui "$BIN" --self-test "$FIXTURE" > "$TEST_ROOT/selftest_teardown.log" 2>&1
TEARDOWN_RC=$?
set -e
if [ "$TEARDOWN_RC" -ge 128 ]; then
    echo "FAIL: --self-test crashed (rc=$TEARDOWN_RC) when the watchdog fired mid-script" >&2
    exit 1
fi
grep -q '^health: timeout$' "$TEST_ROOT/selftest_teardown.log"
echo "ok: late result callback during teardown does not crash (rc=$TEARDOWN_RC)"

echo "=== [6/6] Print-to-PDF check (real ink-on-white pixel verification) ==="
PDF="$TEST_ROOT/print_test.pdf"
MONASTERY_DOCS_DIR="$TEST_ROOT/docs_pdf" run_gui "$BIN" --listen --restore-no --print-to-file "$PDF" "$FIXTURE" > "$TEST_ROOT/pdf.log" 2>&1
grep -q '^health: ok$' "$TEST_ROOT/pdf.log"
grep -q '^pdf_print: success$' "$TEST_ROOT/pdf.log"
head -c 5 "$PDF" | grep -q '^%PDF-'

PDF_TEXT="$(pdftotext "$PDF" -)"
echo "$PDF_TEXT" | grep -q "Chapter One: The Monastery"
pdftoppm -png -r 100 "$PDF" "$TEST_ROOT/pdf_page"

python3 - "$TEST_ROOT" <<'PY'
import glob, os, sys
from PIL import Image

root = sys.argv[1]
pages = sorted(glob.glob(os.path.join(root, "pdf_page-*.png")))
if not pages:
    raise SystemExit("FAIL: pdftoppm produced no PNG pages")

def check_ink_on_white(img, require_ink=True):
    rgb = img.convert("RGB")
    pixels = list(rgb.getdata())
    total = len(pixels)
    white = sum(1 for r, g, b in pixels if r >= 245 and g >= 245 and b >= 245)
    ink = sum(1 for r, g, b in pixels if r <= 80 and g <= 80 and b <= 80)
    achromatic = sum(1 for r, g, b in pixels if (max(r, g, b) - min(r, g, b)) <= 20)
    white_pct = 100.0 * white / total
    ink_pct = 100.0 * ink / total
    achrom_pct = 100.0 * achromatic / total
    ok = (white_pct >= 85.0) and (achrom_pct >= 99.5) and (not require_ink or ink_pct >= 0.3)
    return ok, white_pct, ink_pct, achrom_pct

# Negative self-check: ensure synthetic parchment/neon pages are rejected
parchment_img = Image.new("RGB", (100, 100), (250, 243, 224))
neon_img = Image.new("RGB", (100, 100), (13, 10, 20))
for label, bad_img in (("parchment", parchment_img), ("neon", neon_img)):
    bad_ok, *_ = check_ink_on_white(bad_img, require_ink=False)
    if bad_ok:
        raise SystemExit(f"FAIL: ink-on-white verifier failed to reject synthetic {label} image")

for idx, page_path in enumerate(pages, start=1):
    img = Image.open(page_path)
    ok, white_pct, ink_pct, achrom_pct = check_ink_on_white(img, require_ink=(idx == 1))
    print(f"  page {idx} ({img.width}x{img.height}): white={white_pct:.2f}% ink={ink_pct:.2f}% achromatic={achrom_pct:.2f}%")
    if not ok:
        raise SystemExit(f"FAIL: page {idx} is not clean ink-on-white")

print(f"ok: PDF ink-on-white verified across {len(pages)} rendered page(s)")
PY

echo ""
echo "ALL 6 TEST SUITES PASSED"
