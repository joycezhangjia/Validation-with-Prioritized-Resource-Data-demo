#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
FLEX="$ROOT/models/model-a-no-rtr-change/flexible-levels"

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

stop_pid_file ExaBGP "$FLEX/run/exabgp.pid"
stop_pid_file OpenBGPD "$FLEX/run/bgpd.pid"
stop_pid_file mock-RTR "$FLEX/run/mock-rtr.pid"
