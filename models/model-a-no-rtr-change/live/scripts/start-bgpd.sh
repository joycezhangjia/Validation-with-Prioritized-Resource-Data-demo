#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
LIVE="$ROOT/models/model-a-no-rtr-change/live"

cd "$ROOT"
mkdir -p "$LIVE/logs" "$LIVE/run" "$LIVE/results"

if [ -f "$LIVE/run/bgpd.pid" ] && kill -0 "$(cat "$LIVE/run/bgpd.pid")" 2>/dev/null; then
  echo "OpenBGPD already running: $(cat "$LIVE/run/bgpd.pid")"
  exit 0
fi

BGPD_DEMO_NO_ROOT=1 ./src/bgpd/bgpd -d -f "$LIVE/etc/bgpd-model-a.conf" \
  >"$LIVE/logs/bgpd.log" 2>&1 &
echo $! > "$LIVE/run/bgpd.pid"
echo "Started OpenBGPD: $(cat "$LIVE/run/bgpd.pid")"
