#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
NATIVE="$ROOT/models/model-b-session-priority/native-openbgpd"

cd "$ROOT"
mkdir -p "$NATIVE/logs" "$NATIVE/run" "$NATIVE/results"

if [ -f "$NATIVE/run/bgpd.pid" ] && kill -0 "$(cat "$NATIVE/run/bgpd.pid")" 2>/dev/null; then
  echo "OpenBGPD already running: $(cat "$NATIVE/run/bgpd.pid")"
  exit 0
fi

BGPD_DEMO_NO_ROOT=1 ./src/bgpd/bgpd -d -f "$NATIVE/etc/bgpd-native-model-b.conf" \
  >"$NATIVE/logs/bgpd.log" 2>&1 &
echo $! > "$NATIVE/run/bgpd.pid"
echo "Started OpenBGPD: $(cat "$NATIVE/run/bgpd.pid")"
