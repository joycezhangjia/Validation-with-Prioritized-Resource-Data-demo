#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
MODEL="$ROOT/models/model-c-rtr-metadata/rtr-metadata"

for name in exabgp bgpd mock-rtr-metadata; do
  pidfile="$MODEL/run/$name.pid"
  if [ -f "$pidfile" ]; then
    pid="$(cat "$pidfile")"
    if kill -0 "$pid" 2>/dev/null; then
      kill "$pid" 2>/dev/null || true
      sleep 1
      if kill -0 "$pid" 2>/dev/null; then
        kill -9 "$pid" 2>/dev/null || true
      fi
      echo "Stopped $name: $pid"
    fi
    rm -f "$pidfile"
  fi
done

rm -f "$MODEL/run/bgpd.sock"
