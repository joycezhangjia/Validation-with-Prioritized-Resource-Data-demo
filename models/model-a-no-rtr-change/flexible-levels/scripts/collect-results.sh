#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
FLEX="$ROOT/models/model-a-no-rtr-change/flexible-levels"
SOCK="$FLEX/run/bgpd.sock"

cd "$ROOT"
mkdir -p "$FLEX/results"

./src/bgpctl/bgpctl -s "$SOCK" show rtr > "$FLEX/results/bgpctl-rtr.txt"
./src/bgpctl/bgpctl -s "$SOCK" show summary > "$FLEX/results/bgpctl-summary.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib in > "$FLEX/results/bgpctl-rib-in.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib in detail > "$FLEX/results/bgpctl-rib-in-detail.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib > "$FLEX/results/bgpctl-rib.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib detail > "$FLEX/results/bgpctl-rib-detail.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib ovs valid > "$FLEX/results/bgpctl-rib-ovs-valid.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib ovs not-found > "$FLEX/results/bgpctl-rib-ovs-not-found.txt"

echo "Collected flexible-levels results under $FLEX/results"
