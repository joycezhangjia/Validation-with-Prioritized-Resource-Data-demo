#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
NATIVE="$ROOT/models/model-b-session-priority/native-openbgpd"

cd "$ROOT"
mkdir -p "$NATIVE/logs" "$NATIVE/run" "$NATIVE/results"

if [ -f "$NATIVE/run/exabgp.pid" ] && kill -0 "$(cat "$NATIVE/run/exabgp.pid")" 2>/dev/null; then
  echo "ExaBGP already running: $(cat "$NATIVE/run/exabgp.pid")"
  exit 0
fi

env "exabgp.api.cli=false" exabgp "$NATIVE/exabgp/native-model-b-routes.conf" \
  >"$NATIVE/logs/exabgp.log" 2>&1 &
echo $! > "$NATIVE/run/exabgp.pid"
echo "Started ExaBGP: $(cat "$NATIVE/run/exabgp.pid")"
