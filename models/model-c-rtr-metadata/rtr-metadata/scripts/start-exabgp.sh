#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
MODEL="$ROOT/models/model-c-rtr-metadata/rtr-metadata"

mkdir -p "$MODEL/logs" "$MODEL/run" "$MODEL/results"

pidfile="$MODEL/run/exabgp.pid"
if [ -f "$pidfile" ] && kill -0 "$(cat "$pidfile")" 2>/dev/null; then
  echo "Model C ExaBGP already running: $(cat "$pidfile")"
  exit 0
fi

env exabgp.daemon.user="$(id -un)" \
  exabgp "$MODEL/exabgp/model-c-routes.conf" >"$MODEL/logs/exabgp.log" 2>&1 &
echo $! > "$pidfile"
echo "Started Model C ExaBGP: $(cat "$pidfile")"
