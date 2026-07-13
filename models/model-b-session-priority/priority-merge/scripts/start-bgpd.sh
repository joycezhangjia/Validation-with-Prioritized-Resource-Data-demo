#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
MERGE="$ROOT/models/model-b-session-priority/priority-merge"

cd "$ROOT"
mkdir -p "$MERGE/logs" "$MERGE/run" "$MERGE/results"

if [ -f "$MERGE/run/bgpd.pid" ] && kill -0 "$(cat "$MERGE/run/bgpd.pid")" 2>/dev/null; then
  echo "OpenBGPD already running: $(cat "$MERGE/run/bgpd.pid")"
  exit 0
fi

python3 "$MERGE/scripts/generate_model_b.py"

BGPD_DEMO_NO_ROOT=1 ./src/bgpd/bgpd -d -f "$MERGE/etc/bgpd-priority-merge.conf" \
  >"$MERGE/logs/bgpd.log" 2>&1 &
echo $! > "$MERGE/run/bgpd.pid"
echo "Started OpenBGPD: $(cat "$MERGE/run/bgpd.pid")"
