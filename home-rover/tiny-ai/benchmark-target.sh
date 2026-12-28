#!/bin/sh
# Run from the copied tiny-ai directory on FH8616.
set -u
BIN="${1:-./tiny_ai_bench}"
OUT="${2:-fh8616-tiny-ai-benchmark.txt}"
{
  echo "HOME ROVER Tiny AI target benchmark"
  date 2>/dev/null || true
  uname -a
  echo "--- cpu ---"
  cat /proc/cpuinfo 2>/dev/null
  echo "--- mem before ---"
  grep -E 'MemTotal|MemFree|MemAvailable|Buffers|Cached|Slab' /proc/meminfo 2>/dev/null
  echo "--- processes ---"
  ps 2>/dev/null
  echo "--- run 5000 ---"
  "$BIN" --iterations 5000
  echo "--- mem after 5000 ---"
  grep -E 'MemTotal|MemFree|MemAvailable|Buffers|Cached|Slab' /proc/meminfo 2>/dev/null
  echo "--- run 20000 ---"
  "$BIN" --iterations 20000
  echo "--- mem after 20000 ---"
  grep -E 'MemTotal|MemFree|MemAvailable|Buffers|Cached|Slab' /proc/meminfo 2>/dev/null
} > "$OUT" 2>&1
echo "Wrote $OUT"
