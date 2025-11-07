# run_taskset_oven_loop.sh
#!/usr/bin/env bash
set -euo pipefail
FILE=${1-}
[ -n "$FILE" ] || { echo "Usage: $0 <job file>" >&2; exit 1; }

trap 'echo; echo "Stopping…"; exit 0' INT TERM
while :; do
  ./run_taskset_oven.sh "$FILE" || true
done