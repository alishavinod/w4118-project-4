#!/usr/bin/env bash
set -euo pipefail

sudo chrt --other -p 0 $$ >/dev/null || true

FILE=${1-}
[ -n "$FILE" ] || { echo "Usage: $0 <job file>" >&2; exit 1; }

pids=()
while IFS= read -r n; do
  [ -n "${n// }" ] || continue
  [[ "$n" =~ ^# ]] && continue
  ./fibonacci_cfs "$n" &
  pids+=("$!")
done < "$FILE"

for pid in "${pids[@]}"; do
  wait "$pid" || true
done