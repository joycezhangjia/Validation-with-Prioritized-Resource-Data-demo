#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
LIVE="$ROOT/models/model-a-no-rtr-change/live"

cd "$ROOT"
mkdir -p "$LIVE/logs" "$LIVE/run" "$LIVE/results"

if [ -f "$LIVE/run/exabgp.pid" ] && kill -0 "$(cat "$LIVE/run/exabgp.pid")" 2>/dev/null; then
  echo "ExaBGP already running: $(cat "$LIVE/run/exabgp.pid")"
  exit 0
fi

env "exabgp.api.cli=false" exabgp "$LIVE/exabgp/model-a-routes.conf" \
  >"$LIVE/logs/exabgp.log" 2>&1 &
echo $! > "$LIVE/run/exabgp.pid"
echo "Started ExaBGP: $(cat "$LIVE/run/exabgp.pid")"
