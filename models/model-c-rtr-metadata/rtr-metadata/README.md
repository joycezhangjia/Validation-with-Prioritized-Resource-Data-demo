# Model C: RTR Metadata / Tagging Extension PoC

This demo implements Model C as a proof-of-concept RTR metadata/tagging
extension.  Unlike Model B, where priority is configured locally per RTR
session on the router, Model C carries a priority value inside the RTR Prefix
PDU for each validation object.

This is intentionally a protocol-change PoC, not a standards-compliant RTR
extension.  The demo reuses the reserved `zero` byte in IPv4/IPv6 Prefix PDUs
as an 8-bit priority value:

- `0`: no per-object priority metadata; fall back to local RTR session priority.
- `1..255`: per-object validation priority carried by the RTR cache.

## What This Demonstrates

- A single RTR session can carry validation objects with mixed priorities.
- The router can keep one validation table while preserving per-object priority.
- Router policy can match the decisive validation priority:
  - priority 100 invalid: deny.
  - priority 50 invalid: lower local preference.
  - priority 10 invalid: attach an audit community.

## Inputs

- One metadata-capable RTR cache on `127.0.0.1:8341`.
- Eight VRPs covering three logical sources:
  - L1 RPKI-like authoritative data: priority 100.
  - L2 local supplemental data: priority 50.
  - L3 AI/IRR-like supplemental data: priority 10.
- Six injected BGP routes from ExaBGP.

## Expected Route Outcomes

| Prefix | Route origin | Decisive evidence | Expected action |
| --- | ---: | --- | --- |
| `10.0.1.0/24` | AS65010 | L1 valid, priority 100 | accept |
| `10.0.2.0/24` | AS65021 | L1 invalid, priority 100 | deny |
| `10.0.3.0/24` | AS65099 | L1 invalid beats L2 valid | deny |
| `10.0.4.0/24` | AS65041 | L2 invalid, priority 50 | accept with localpref 50 |
| `10.0.5.0/24` | AS65050 | L2 valid beats L3 invalid | accept |
| `10.0.6.0/24` | AS65061 | L3 invalid, priority 10 | accept with large-community `65001:100:3` |

## Run

From the repository root:

```sh
models/model-c-rtr-metadata/rtr-metadata/scripts/stop-model-c.sh || true
models/model-c-rtr-metadata/rtr-metadata/scripts/start-mock-rtr.sh
models/model-c-rtr-metadata/rtr-metadata/scripts/start-bgpd.sh
models/model-c-rtr-metadata/rtr-metadata/scripts/start-exabgp.sh
sleep 8
models/model-c-rtr-metadata/rtr-metadata/scripts/collect-results.sh
models/model-c-rtr-metadata/rtr-metadata/scripts/stop-model-c.sh
```

Results are written under `results/`.

