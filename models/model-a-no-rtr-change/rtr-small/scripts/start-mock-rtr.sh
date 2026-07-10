#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
DATA=${DATA:-/home/zj/prioritized-validation/cro_initial.json}
SMALL="$ROOT/models/model-a-no-rtr-change/rtr-small"

cd "$ROOT"
mkdir -p "$SMALL/logs" "$SMALL/run" "$SMALL/results"

if [ -f "$SMALL/run/mock-rtr.pid" ] && kill -0 "$(cat "$SMALL/run/mock-rtr.pid")" 2>/dev/null; then
  echo "mock RTR already running: $(cat "$SMALL/run/mock-rtr.pid")"
  exit 0
fi

python3 "$SMALL/scripts/mock_rtr_cache.py" --json "$DATA" --host 127.0.0.1 --port 8323 \
  >"$SMALL/logs/mock-rtr.log" 2>&1 &
echo $! > "$SMALL/run/mock-rtr.pid"
echo "Started mock RTR cache: $(cat "$SMALL/run/mock-rtr.pid")"
