#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
MERGE="$ROOT/models/model-b-session-priority/priority-merge"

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

stop_pid_file ExaBGP "$MERGE/run/exabgp.pid"
stop_pid_file OpenBGPD "$MERGE/run/bgpd.pid"
