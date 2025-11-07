#!/usr/bin/env bash
set -euo pipefail
FILE=${1-}
[ -n "$FILE" ] || { echo "Usage: $0 <job file>" >&2; exit 1; }
pids=""
while IFS= read -r n; do
  ./fibonacci_oven "$n" &
  pids="$pids $!"
done < "$FILE"
wait $pids