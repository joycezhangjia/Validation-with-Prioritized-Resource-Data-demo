#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
SMALL="$ROOT/models/model-a-no-rtr-change/rtr-small"
SOCK="$SMALL/run/bgpd.sock"

cd "$ROOT"
mkdir -p "$SMALL/results"

./src/bgpctl/bgpctl -s "$SOCK" show rtr > "$SMALL/results/bgpctl-rtr.txt"
./src/bgpctl/bgpctl -s "$SOCK" show summary > "$SMALL/results/bgpctl-summary.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib in > "$SMALL/results/bgpctl-rib-in.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib in detail > "$SMALL/results/bgpctl-rib-in-detail.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib > "$SMALL/results/bgpctl-rib.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib detail > "$SMALL/results/bgpctl-rib-detail.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib ovs valid > "$SMALL/results/bgpctl-rib-ovs-valid.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib ovs not-found > "$SMALL/results/bgpctl-rib-ovs-not-found.txt"

echo "Collected RTR small-demo results under $SMALL/results"
