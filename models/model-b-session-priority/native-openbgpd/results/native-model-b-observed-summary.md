# Model B Native OpenBGPD Observed Results

## Setup

- Modified router: OpenBGPD.
- RTR sessions: 3.
- RTR payload changes: none.
- Local session priorities:
  - L1 `level1-rpki`: priority 100.
  - L2 `level2-local-supplemental`: priority 50.
  - L3 `level3-ai-supplemental`: priority 10.
- Injected BGP routes: 6.

## What To Verify

- `show rtr` displays each RTR session's configured priority.
- `show rib in detail` displays OVS state and decisive priority.
- `10.0.3.0/24` is invalid at priority 100 even though L2 has a valid assertion.
- `10.0.5.0/24` is valid at priority 50 even though L3 has an invalid assertion.
- `10.0.4.0/24` is invalid at priority 50 and receives localpref 50.
- `10.0.6.0/24` is invalid at priority 10 and receives large-community 65001:100:3.
