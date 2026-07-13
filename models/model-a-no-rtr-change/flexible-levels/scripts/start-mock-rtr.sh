#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
FLEX="$ROOT/models/model-a-no-rtr-change/flexible-levels"

cd "$ROOT"
mkdir -p "$FLEX/logs" "$FLEX/run" "$FLEX/results"

if [ -f "$FLEX/run/mock-rtr.pid" ] && kill -0 "$(cat "$FLEX/run/mock-rtr.pid")" 2>/dev/null; then
  echo "mock RTR already running: $(cat "$FLEX/run/mock-rtr.pid")"
  exit 0
fi

python3 "$ROOT/models/model-a-no-rtr-change/rtr-small/scripts/mock_rtr_cache.py" \
  --json "$FLEX/data/level1-rpki.json" --host 127.0.0.1 --port 8324 \
  >"$FLEX/logs/mock-rtr.log" 2>&1 &
echo $! > "$FLEX/run/mock-rtr.pid"
echo "Started mock RTR cache: $(cat "$FLEX/run/mock-rtr.pid")"
