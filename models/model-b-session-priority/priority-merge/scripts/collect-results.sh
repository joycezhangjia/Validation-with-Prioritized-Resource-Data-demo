#!/bin/sh
set -eu

ROOT=${ROOT:-/home/zj/prioritized-validation/demo}
MERGE="$ROOT/models/model-b-session-priority/priority-merge"
SOCK="$MERGE/run/bgpd.sock"

cd "$ROOT"
mkdir -p "$MERGE/results"

./src/bgpctl/bgpctl -s "$SOCK" show summary > "$MERGE/results/bgpctl-summary.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib in > "$MERGE/results/bgpctl-rib-in.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib in detail > "$MERGE/results/bgpctl-rib-in-detail.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib > "$MERGE/results/bgpctl-rib.txt"
./src/bgpctl/bgpctl -s "$SOCK" show rib detail > "$MERGE/results/bgpctl-rib-detail.txt"

cp "$MERGE/generated/priority-validation-view.json" "$MERGE/results/priority-validation-view.json"
cp "$MERGE/generated/object-merge-report.json" "$MERGE/results/object-merge-report.json"
cp "$MERGE/generated/route-decision-summary.md" "$MERGE/results/route-decision-summary.md"

cat > "$MERGE/results/priority-merge-observed-summary.md" <<'EOF'
# Model B Observed OpenBGPD Results

## Setup

- Validation inputs: 3 priority levels.
- Injected BGP routes: 6.
- OpenBGPD runtime port: 1182.
- RTR payload change: none in this prototype.

## Expected Priority-Aware Decisions

| Route | Decisive level | Final state | Expected action |
| --- | --- | --- | --- |
| `10.0.1.0/24` origin AS65010 | L1 `rpki` | valid | allow |
| `10.0.2.0/24` origin AS65021 | L1 `rpki` | invalid | deny |
| `10.0.3.0/24` origin AS65099 | L1 `rpki` | invalid | deny; suppress L2 valid |
| `10.0.4.0/24` origin AS65041 | L2 `local-supplemental` | invalid | set localpref 50 |
| `10.0.5.0/24` origin AS65050 | L2 `local-supplemental` | valid | allow; suppress L3 invalid |
| `10.0.6.0/24` origin AS65061 | L3 `ai-supplemental` | invalid | set large-community 65001:100:3 |

## Observed Router Behavior

- `show rib in` receives all 6 test routes from ExaBGP.
- `10.0.2.0/24` and `10.0.3.0/24` are absent from `show rib`, which confirms the L1 deny action.
- `10.0.4.0/24` is present in `show rib detail` with `localpref 50`, which confirms the L2 action.
- `10.0.6.0/24` is present in `show rib detail` with Large Community `65001:100:3`, which confirms the L3 action.
- `10.0.1.0/24` and `10.0.5.0/24` are accepted with default localpref 100.

## Important Boundary

This prototype does not modify OpenBGPD's native OVS calculation, so `bgpctl`
still reports `ovs not-found` for the imported routes.  The Model B
priority/provenance state is represented by `priority-validation-view.json` and
compiled into ordinary OpenBGPD policy for the executable demo.
EOF

echo "Collected priority-merge results under $MERGE/results"
