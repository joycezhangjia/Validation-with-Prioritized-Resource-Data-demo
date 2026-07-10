#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
SMALL="$ROOT/models/model-a-no-rtr-change/rtr-small"

stop_pid_file() {
  name="$1"
  file="$2"
  if [ -f "$file" ] && kill -0 "$(cat "$file")" 2>/dev/null; then
    kill "$(cat "$file")"
    echo "Stopped $name: $(cat "$file")"
  else
    echo "$name is not running"
  fi
}

stop_pid_file ExaBGP "$SMALL/run/exabgp.pid"
stop_pid_file OpenBGPD "$SMALL/run/bgpd.pid"
stop_pid_file mock-RTR "$SMALL/run/mock-rtr.pid"
