#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
SMALL="$ROOT/models/model-a-no-rtr-change/rtr-small"

cd "$ROOT"
mkdir -p "$SMALL/logs" "$SMALL/run" "$SMALL/results"

if [ -f "$SMALL/run/exabgp.pid" ] && kill -0 "$(cat "$SMALL/run/exabgp.pid")" 2>/dev/null; then
  echo "ExaBGP already running: $(cat "$SMALL/run/exabgp.pid")"
  exit 0
fi

env "exabgp.api.cli=false" exabgp "$SMALL/exabgp/rtr-small-routes.conf" \
  >"$SMALL/logs/exabgp.log" 2>&1 &
echo $! > "$SMALL/run/exabgp.pid"
echo "Started ExaBGP: $(cat "$SMALL/run/exabgp.pid")"
