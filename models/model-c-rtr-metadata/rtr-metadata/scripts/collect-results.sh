#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
MODEL="$ROOT/models/model-c-rtr-metadata/rtr-metadata"
SOCK="$MODEL/run/bgpd.sock"

cd "$ROOT"
mkdir -p "$MODEL/results"

./src/bgpctl/bgpctl -s "$SOCK" show rtr > "$MODEL/results/bgpctl-rtr.txt"
./src/bgpctl/bgpctl -s "$SOCK" show summary > "$MODEL/results/bgpctl-summary.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib in > "$MODEL/results/bgpctl-rib-in.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib in detail > "$MODEL/results/bgpctl-rib-in-detail.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib > "$MODEL/results/bgpctl-rib.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib detail > "$MODEL/results/bgpctl-rib-detail.txt"
./src/bgpctl/bgpctl -s "$SOCK" -j show rib in > "$MODEL/results/bgpctl-rib-in.json"

cat > "$MODEL/results/model-c-observed-summary.md" <<'EOF'
# Model C RTR Metadata PoC Observed Results

## Setup

- Modified router: OpenBGPD with Model B priority-aware ROV plus Model C RTR metadata parsing.
- RTR sessions: 1.
- RTR payload change: per-VRP priority is carried in the IPv4 Prefix PDU reserved byte.
- Session priority: default/fallback only.
- Injected BGP routes: 6.

## What To Verify

- `show rtr` displays a single RTR session.
- The mock RTR log shows mixed per-object priorities in one cache stream.
- `show rib in detail` displays decisive priorities 100, 50, and 10 from RTR metadata.
- `10.0.3.0/24` is invalid at priority 100 even though lower-priority evidence is valid.
- `10.0.5.0/24` is valid at priority 50 even though lower-priority evidence is invalid.
- `10.0.4.0/24` is invalid at priority 50 and receives localpref 50.
- `10.0.6.0/24` is invalid at priority 10 and receives large-community 65001:100:3.
EOF

echo "Collected Model C results under $MODEL/results"
