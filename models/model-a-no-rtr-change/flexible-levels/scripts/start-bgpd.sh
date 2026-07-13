#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
FLEX="$ROOT/models/model-a-no-rtr-change/flexible-levels"

cd "$ROOT"
mkdir -p "$FLEX/logs" "$FLEX/run" "$FLEX/results"

if [ -f "$FLEX/run/bgpd.pid" ] && kill -0 "$(cat "$FLEX/run/bgpd.pid")" 2>/dev/null; then
  echo "OpenBGPD already running: $(cat "$FLEX/run/bgpd.pid")"
  exit 0
fi

BGPD_DEMO_NO_ROOT=1 ./src/bgpd/bgpd -d -f "$FLEX/etc/bgpd-flexible-levels.conf" \
  >"$FLEX/logs/bgpd.log" 2>&1 &
echo $! > "$FLEX/run/bgpd.pid"
echo "Started OpenBGPD: $(cat "$FLEX/run/bgpd.pid")"
