# 2026-06-10 Scale Benchmark

This benchmark compares the performance-relevant overhead of the three
deployment models using real 2026-06-10 data sampled from the read-only 72
server.

The benchmark is intentionally separate from the six-route functional demos:

- The six-route demos prove deployment behavior and policy correctness.
- This benchmark measures scaling behavior using larger route and validation
  data sets.

## Data

Raw sampled data is stored under `raw/`:

- `bgp_routes.tsv`: IPv4 BGP routes, `prefix asn`.
- `roa.tsv`: IPv4 ROA VRPs, `prefix maxLength asn`, used as L1.
- `operator-supplemental.tsv`: IPv4 operator-supplied supplemental VRPs, used as L2.
- `irr.tsv`: IPv4 IRR-derived VRPs, used as L3.

The first run uses IPv4 only because the current mock RTR payload scripts in the
demo are IPv4-oriented.  The OpenBGPD parser change for Model C also handles
IPv6 Prefix PDUs, so IPv6 can be added as a second benchmark.

## Metrics

For each scale point:

- generated input size for each model;
- OpenBGPD `bgpd -n` configuration parse time and peak RSS;
- RTR payload construction time and bytes;
- route validation simulation time and peak RSS using the same priority-safe
  prefix-covering semantics for A/B/C.

## Models

- Model A: L1 remains RTR/OVS; L2/L3 are compiled into source-separated
  `origin-set` policy inputs.  The scale-sensitive part is config size and
  parser load.
- Model B: RTR payload is unchanged; priority is configured per local RTR
  session on the router.
- Model C: priority is carried per VRP in RTR Prefix PDU metadata.
