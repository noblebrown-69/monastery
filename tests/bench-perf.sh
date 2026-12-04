#!/usr/bin/env bash
# Repeatable headless performance benchmark for Monastery on a Linux desktop (or laptop).
# Runs strictly on an isolated virtual X display (Xvfb/Xvnc, never on :0),
# isolates all temp files/docs/extracted AppImage dirs in a single temp root,
# and tears down its entire process group on EXIT.
set -euo pipefail

# Put this benchmark in its own process group so the EXIT trap can safely kill
# the entire process group without affecting the caller.
if [ "${MONASTERY_BENCH_PG_LEADER:-0}" != "1" ] && command -v setsid >/dev/null 2>&1; then
    export MONASTERY_BENCH_PG_LEADER=1
    exec setsid -w "$0" "$@"
fi

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$ROOT/build/Monastery}"
if [ ! -x "$BIN" ]; then
    echo "ERROR: binary not found or not executable: $BIN" >&2
    exit 1
fi

if [ "${ODA_ARC_RUN+set}" = "set" ]; then
    ARC="$ODA_ARC_RUN"
else
    ARC="$(command -v oda-arc-run 2>/dev/null || echo "$HOME/.local/bin/oda-arc-run")"
fi
if [ -n "$ARC" ] && [ ! -x "$ARC" ]; then
    echo "ERROR: oda-arc-run not found or not executable: $ARC (set ODA_ARC_RUN to configure)" >&2
    exit 1
fi
for tool in python3 /usr/bin/time; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "ERROR: required benchmark dependency missing: $tool" >&2
        exit 1
    fi
done

run_gui() {
    if [ -n "$ARC" ]; then
        timeout 25 "$ARC" "$@"
    else
        timeout 25 "$@"
    fi
}

BENCH_TMP="$(mktemp -d /tmp/monastery-bench-XXXXXX)"
BENCH_DOCS="$BENCH_TMP/docs"
BENCH_WORK_TMP="$BENCH_TMP/tmp"
mkdir -p "$BENCH_DOCS" "$BENCH_WORK_TMP"
export MONASTERY_DOCS_DIR="$BENCH_DOCS"
export TMPDIR="$BENCH_WORK_TMP"

FIXTURE="$BENCH_TMP/monastery_bench_large.html"
DOCX_OUT="$BENCH_TMP/monastery_bench_large.docx"
RT_OUT="$BENCH_TMP/monastery_bench_roundtrip.html"

XSERVER_PID=""
MEM_PGID=""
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
    if [ -n "$MEM_PGID" ]; then
        kill -TERM -- -"$MEM_PGID" 2>/dev/null || true
    fi
    if [ -n "$XSERVER_PID" ]; then
        kill -TERM "$XSERVER_PID" 2>/dev/null || true
    fi
    if [ "$SELF_PGID" = "$$" ]; then
        trap '' TERM
        kill -TERM -- -"$$" 2>/dev/null || true
    fi
    sleep 0.25
    if [ -n "$MEM_PGID" ]; then
        kill -KILL -- -"$MEM_PGID" 2>/dev/null || true
    fi
    if [ -n "$XSERVER_PID" ]; then
        kill -KILL "$XSERVER_PID" 2>/dev/null || true
    fi
    rm -rf "$BENCH_TMP" 2>/dev/null || true
    cleanup_stale_tmp
    exit "$rc"
}
trap cleanup EXIT INT TERM HUP

# Start an isolated virtual X display (prefer Xvfb; fall back to local-only Xvnc
# with RFB disabled). Never touch the real desktop display (:0).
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

python3 - "$FIXTURE" <<'PY'
import sys, re
out = sys.argv[1]
parts = ["<h1>Synthetic Manuscript — Chapter One</h1>"]
para_base = (
    "The parchment rested upon the dark desk while rain tapped softly against the narrow windowpane. "
    "In this <strong>synthetic benchmark</strong> paragraph, we include <em>italicized reflections</em>, "
    "<span style=\"font-family:Georgia;font-size:13pt;\">styled typography spans</span>, and steady prose "
    "meant to exercise layout, word counting, serialization, and selection inspection across a realistic book chapter. "
)
for i in range(1, 241):
    if i % 30 == 1 and i > 1:
        parts.append(f"<h2>Section {i // 30 + 1}</h2>")
    if i % 40 == 0:
        parts.append(
            "<table><tr><th>Item</th><th>Status</th><th>Notes</th></tr>"
            f"<tr><td>Draft {i}</td><td>Review</td><td>Synthetic table cell content for testing.</td></tr>"
            "</table>"
        )
    if i % 60 == 0:
        parts.append(
            "<ul class=\"checklist\">"
            "<li class=\"task\"><input type=\"checkbox\" contenteditable=\"false\"><span>Check pacing and rhythm</span></li>"
            "<li class=\"task done\"><input type=\"checkbox\" checked contenteditable=\"false\"><span>Verify formatting round trip</span></li>"
            "</ul>"
        )
    parts.append(f"<p>Paragraph {i}. {para_base}</p>")
html = "\n".join(parts)
with open(out, "w", encoding="utf-8") as f:
    f.write(html)
words = len(re.sub(r"<[^>]+>", " ", html).split())
print(f"fixture: {out} ({len(html)} bytes, ~{words} words)")
PY

case "$BIN" in
    *.AppImage|*.appimage)
        ;;
    *)
        export LD_LIBRARY_PATH="$HOME/.local/opt/qt6-webengine/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
        export QTWEBENGINEPROCESS_PATH="$HOME/.local/opt/qt6-webengine/usr/lib/qt6/libexec/QtWebEngineProcess"
        export QTWEBENGINE_RESOURCES_PATH="$HOME/.local/opt/qt6-webengine/usr/share/qt6/resources"
        export QTWEBENGINE_LOCALES_PATH="$HOME/.local/opt/qt6-webengine/usr/share/qt6/translations/qtwebengine_locales"
        export QTWEBENGINE_DICTIONARIES_PATH="$ROOT/dictionaries"
        export QTWEBENGINE_DISABLE_SANDBOX=1
        ;;
esac

echo "=== 1. Headless --convert (HTML -> DOCX -> HTML) ==="
/usr/bin/time -f "convert_html_to_docx: wall=%es max_rss=%MKB" "$BIN" --convert "$FIXTURE" "$DOCX_OUT" | grep -E '^(format|table_count|has_font_span|health):'
/usr/bin/time -f "convert_docx_to_html: wall=%es max_rss=%MKB" "$BIN" --convert "$DOCX_OUT" "$RT_OUT" | grep -E '^(format|table_count|has_font_span|health):'

echo "=== 2. Startup + --listen (3 runs, 11.8k-word doc) ==="
for run in 1 2 3; do
    t0=$(date +%s%3N)
    out=$(run_gui "$BIN" --listen --restore-no "$FIXTURE" 2>&1)
    t1=$(date +%s%3N)
    health=$(echo "$out" | grep -E '^health:' | tail -1 || true)
    echo "listen_run_$run: $((t1 - t0)) ms | $health"
done

echo "=== 3. Live WebEngine Renderer Microbenchmark (--bench) ==="
t0=$(date +%s%3N)
bench_out=$(run_gui "$BIN" --bench "$FIXTURE" 2>&1)
t1=$(date +%s%3N)
echo "bench_total_wall_ms: $((t1 - t0))"
echo "$bench_out" | grep -E '^(bench_|health:)'

echo "=== 4. Memory (RSS + PSS at t=4s on 11.8k-word doc) ==="
if [ -n "$ARC" ]; then
    setsid "$ARC" "$BIN" "$FIXTURE" >/dev/null 2>&1 &
else
    setsid "$BIN" "$FIXTURE" >/dev/null 2>&1 &
fi
MEM_PGID=$!
sleep 4
for p in $(pgrep -g "$MEM_PGID" 2>/dev/null || true); do
    cmd=$(ps -p "$p" -o comm= 2>/dev/null || true)
    case "$cmd" in
        Monastery|QtWebEngineProc*)
            rss=$(ps -p "$p" -o rss= 2>/dev/null | tr -d ' ')
            pss=$(awk '/^Pss:/{print $2}' "/proc/$p/smaps_rollup" 2>/dev/null || echo "n/a")
            args=$(ps -p "$p" -o args= 2>/dev/null | cut -c1-100)
            printf "pid=%-7s rss=%-9sKB pss=%-9sKB %s\n" "$p" "$rss" "$pss" "$args"
            ;;
    esac
done
kill -TERM -- -"$MEM_PGID" 2>/dev/null || true
wait "$MEM_PGID" 2>/dev/null || true
MEM_PGID=""
