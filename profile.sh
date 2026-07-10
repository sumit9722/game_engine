#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"
RENDERER="$BUILD_DIR/Renderer"
BENCHMARK="$BUILD_DIR/Engine_Benchmark"
REPORT="$SCRIPT_DIR/BENCHMARKS.md"

if [ ! -f "$RENDERER" ] || [ ! -f "$BENCHMARK" ]; then
    echo "Building project..."
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR" && cmake .. && make -j"$(nproc)"
    cd "$SCRIPT_DIR"
fi

echo "# Performance Report" > "$REPORT"
echo "" >> "$REPORT"
echo "Generated: $(date -u '+%Y-%m-%d %H:%M:%S UTC')" >> "$REPORT"
echo "CPU: $(lscpu | grep 'Model name' | sed 's/Model name:\s*//')" >> "$REPORT"
echo "Cores: $(nproc)" >> "$REPORT"
echo "" >> "$REPORT"

echo "## Google Benchmark Results" >> "$REPORT"
echo "" >> "$REPORT"
echo '```' >> "$REPORT"
cd "$BUILD_DIR" && ./Engine_Benchmark --benchmark_format=console 2>&1 | tee -a "$REPORT"
cd "$SCRIPT_DIR"
echo '```' >> "$REPORT"
echo "" >> "$REPORT"

echo "## Cache Performance (perf stat)" >> "$REPORT"
echo "" >> "$REPORT"
echo '```' >> "$REPORT"

if command -v perf &> /dev/null; then
    perf stat -e cache-misses,cache-references,L1-dcache-load-misses,L1-dcache-loads,instructions,cycles \
        "$RENDERER" 2>&1 | grep -E "(cache|L1|instructions|cycles|seconds|Performance)" >> "$REPORT" || \
    echo "perf stat requires elevated permissions. Run with: sudo ./profile.sh" >> "$REPORT"
else
    echo "perf not found. Install with: sudo apt install linux-tools-common linux-tools-$(uname -r)" >> "$REPORT"
fi

echo '```' >> "$REPORT"
echo "" >> "$REPORT"

echo "## Key Metrics for Resume" >> "$REPORT"
echo "" >> "$REPORT"
echo "Fill in after running:" >> "$REPORT"
echo "- Single-threaded latency: ___ ms/frame" >> "$REPORT"
echo "- Multi-threaded (tiled) latency: ___ ms/frame" >> "$REPORT"
echo "- Multi-threaded SIMD latency: ___ ms/frame" >> "$REPORT"
echo "- Speedup (single → SIMD+tiled): ___x" >> "$REPORT"
echo "- L1 cache miss rate: ___%"  >> "$REPORT"
echo "" >> "$REPORT"

echo "Report written to: $REPORT"
