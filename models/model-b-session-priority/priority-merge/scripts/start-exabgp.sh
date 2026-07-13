#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
MERGE="$ROOT/models/model-b-session-priority/priority-merge"

cd "$ROOT"
mkdir -p "$MERGE/logs" "$MERGE/run" "$MERGE/results"

if [ -f "$MERGE/run/exabgp.pid" ] && kill -0 "$(cat "$MERGE/run/exabgp.pid")" 2>/dev/null; then
  echo "ExaBGP already running: $(cat "$MERGE/run/exabgp.pid")"
  exit 0
fi

python3 "$MERGE/scripts/generate_model_b.py"

env "exabgp.api.cli=false" exabgp "$MERGE/exabgp/priority-merge-routes.conf" \
  >"$MERGE/logs/exabgp.log" 2>&1 &
echo $! > "$MERGE/run/exabgp.pid"
echo "Started ExaBGP: $(cat "$MERGE/run/exabgp.pid")"
