#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
MODEL="$ROOT/models/model-c-rtr-metadata/rtr-metadata"

mkdir -p "$MODEL/logs" "$MODEL/run" "$MODEL/results"

pidfile="$MODEL/run/mock-rtr-metadata.pid"
if [ -f "$pidfile" ] && kill -0 "$(cat "$pidfile")" 2>/dev/null; then
  echo "metadata mock RTR already running: $(cat "$pidfile")"
  exit 0
fi

python3 "$MODEL/scripts/mock_rtr_metadata_cache.py" \
  --json "$MODEL/data/metadata-vrps.json" \
  --host 127.0.0.1 \
  --port 8341 \
  --session-id 8341 \
  --serial 1 >"$MODEL/logs/mock-rtr-metadata.log" 2>&1 &
echo $! > "$pidfile"
echo "Started metadata mock RTR: $(cat "$pidfile")"
