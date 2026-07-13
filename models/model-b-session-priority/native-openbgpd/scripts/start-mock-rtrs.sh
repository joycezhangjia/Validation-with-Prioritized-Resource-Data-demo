#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
NATIVE="$ROOT/models/model-b-session-priority/native-openbgpd"
MOCK="$ROOT/models/model-a-no-rtr-change/rtr-small/scripts/mock_rtr_cache.py"

cd "$ROOT"
mkdir -p "$NATIVE/logs" "$NATIVE/run" "$NATIVE/results"

start_one() {
  name="$1"
  port="$2"
  json="$3"
  pidfile="$NATIVE/run/$name.pid"
  if [ -f "$pidfile" ] && kill -0 "$(cat "$pidfile")" 2>/dev/null; then
    echo "$name already running: $(cat "$pidfile")"
    return
  fi
  python3 "$MOCK" --json "$json" --host 127.0.0.1 --port "$port" \
    --session-id "$port" --serial 1 >"$NATIVE/logs/$name.log" 2>&1 &
  echo $! > "$pidfile"
  echo "Started $name: $(cat "$pidfile")"
}

start_one mock-rtr-l1 8331 "$NATIVE/data/level1-rpki.json"
start_one mock-rtr-l2 8332 "$NATIVE/data/level2-local.json"
start_one mock-rtr-l3 8333 "$NATIVE/data/level3-ai.json"
