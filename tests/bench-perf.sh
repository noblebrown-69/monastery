#!/usr/bin/env bash
# Repeatable performance benchmark for Monastery on Aegis (or WD laptop).
# Uses a synthetic 11k-word HTML fixture in /tmp; never touches user Docs/.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$ROOT/build/Monastery}"
FIXTURE="/tmp/monastery_bench_large.html"
DOCX_OUT="/tmp/monastery_bench_large.docx"
RT_OUT="/tmp/monastery_bench_roundtrip.html"
BENCH_DOCS="$(mktemp -d /tmp/monastery-bench-docs-XXXXXX)"
trap 'rm -rf "$BENCH_DOCS"' EXIT
export MONASTERY_DOCS_DIR="$BENCH_DOCS"

if [ ! -x "$BIN" ]; then
    echo "ERROR: binary not found or not executable: $BIN" >&2
    exit 1
fi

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

RUN_ENV=()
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

ARC="/home/franklin/.local/bin/oda-arc-run"
echo "=== 2. Startup + --listen (3 runs, 11.8k-word doc) ==="
for run in 1 2 3; do
    t0=$(date +%s%3N)
    out=$(timeout 25 "$ARC" "$BIN" --listen --restore-no "$FIXTURE" 2>&1)
    t1=$(date +%s%3N)
    health=$(echo "$out" | grep -E '^health:' | tail -1 || true)
    echo "listen_run_$run: $((t1 - t0)) ms | $health"
done

echo "=== 3. Live WebEngine Renderer Microbenchmark (--bench) ==="
t0=$(date +%s%3N)
bench_out=$(timeout 25 "$ARC" "$BIN" --bench "$FIXTURE" 2>&1)
t1=$(date +%s%3N)
echo "bench_total_wall_ms: $((t1 - t0))"
echo "$bench_out" | grep -E '^(bench_|health:)'

echo "=== 4. Memory (RSS + PSS at t=4s on 11.8k-word doc) ==="
"$ARC" "$BIN" "$FIXTURE" >/dev/null 2>&1 &
PID=$!
sleep 4
for p in $(pgrep -f "Monastery|QtWebEngineProcess" || true); do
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
kill "$PID" 2>/dev/null || true
wait "$PID" 2>/dev/null || true
pkill -f "$BIN $FIXTURE" 2>/dev/null || true
