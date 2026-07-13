#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
FLEX="$ROOT/models/model-a-no-rtr-change/flexible-levels"

cd "$ROOT"
mkdir -p "$FLEX/logs" "$FLEX/run" "$FLEX/results"

if [ -f "$FLEX/run/exabgp.pid" ] && kill -0 "$(cat "$FLEX/run/exabgp.pid")" 2>/dev/null; then
  echo "ExaBGP already running: $(cat "$FLEX/run/exabgp.pid")"
  exit 0
fi

env "exabgp.api.cli=false" exabgp "$FLEX/exabgp/flexible-levels-routes.conf" \
  >"$FLEX/logs/exabgp.log" 2>&1 &
echo $! > "$FLEX/run/exabgp.pid"
echo "Started ExaBGP: $(cat "$FLEX/run/exabgp.pid")"
