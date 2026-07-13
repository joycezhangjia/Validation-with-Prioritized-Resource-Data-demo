#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
NATIVE="$ROOT/models/model-b-session-priority/native-openbgpd"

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

stop_pid_file ExaBGP "$NATIVE/run/exabgp.pid"
stop_pid_file OpenBGPD "$NATIVE/run/bgpd.pid"
stop_pid_file mock-rtr-l1 "$NATIVE/run/mock-rtr-l1.pid"
stop_pid_file mock-rtr-l2 "$NATIVE/run/mock-rtr-l2.pid"
stop_pid_file mock-rtr-l3 "$NATIVE/run/mock-rtr-l3.pid"
