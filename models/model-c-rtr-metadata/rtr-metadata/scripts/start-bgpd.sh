#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
MODEL="$ROOT/models/model-c-rtr-metadata/rtr-metadata"

cd "$ROOT"
mkdir -p "$MODEL/logs" "$MODEL/run" "$MODEL/results"

pidfile="$MODEL/run/bgpd.pid"
if [ -f "$pidfile" ] && kill -0 "$(cat "$pidfile")" 2>/dev/null; then
  echo "Model C bgpd already running: $(cat "$pidfile")"
  exit 0
fi

BGPD_DEMO_NO_ROOT=1 ./src/bgpd/bgpd -d -f "$MODEL/etc/bgpd-model-c.conf" >"$MODEL/logs/bgpd.log" 2>&1 &
echo $! > "$pidfile"
echo "Started Model C bgpd: $(cat "$pidfile")"
