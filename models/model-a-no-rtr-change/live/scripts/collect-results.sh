#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
LIVE="$ROOT/models/model-a-no-rtr-change/live"
SOCK="$LIVE/run/bgpd.sock"

cd "$ROOT"
mkdir -p "$LIVE/results"

./src/bgpctl/bgpctl -s "$SOCK" show summary > "$LIVE/results/bgpctl-summary.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib in > "$LIVE/results/bgpctl-rib-in.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib in detail > "$LIVE/results/bgpctl-rib-in-detail.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib > "$LIVE/results/bgpctl-rib.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib detail > "$LIVE/results/bgpctl-rib-detail.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib ovs valid > "$LIVE/results/bgpctl-rib-ovs-valid.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib ovs not-found > "$LIVE/results/bgpctl-rib-ovs-not-found.txt"

echo "Collected live OpenBGPD results under $LIVE/results"
