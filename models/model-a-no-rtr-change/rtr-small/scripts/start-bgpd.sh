#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
SMALL="$ROOT/models/model-a-no-rtr-change/rtr-small"

cd "$ROOT"
mkdir -p "$SMALL/logs" "$SMALL/run" "$SMALL/results"

if [ -f "$SMALL/run/bgpd.pid" ] && kill -0 "$(cat "$SMALL/run/bgpd.pid")" 2>/dev/null; then
  echo "OpenBGPD already running: $(cat "$SMALL/run/bgpd.pid")"
  exit 0
fi

BGPD_DEMO_NO_ROOT=1 ./src/bgpd/bgpd -d -f "$SMALL/etc/bgpd-rtr-small.conf" \
  >"$SMALL/logs/bgpd.log" 2>&1 &
echo $! > "$SMALL/run/bgpd.pid"
echo "Started OpenBGPD: $(cat "$SMALL/run/bgpd.pid")"
