# 2026-06-10 Full-ROA Benchmark

This benchmark compares ordinary ROA-only route origin validation (`R`) with
the three prioritized-validation deployment models implemented in this
repository.

## Dataset

- Route sample: 250,000 unique routes from the 2026-06-10 BGP RIB.
- Level 1: all 941,946 ROA VRPs available on 2026-06-10.
- Level 2: 250,000 operator-supplied supplemental records.
- Level 3: 250,000 IRR-derived supplemental records.
- AFI mix for routes and both supplemental samples: 201,145 IPv4 and 48,855
  IPv6 records.

The source server is read only. `scripts/extract_full_roa_dataset.py` streams
the inputs over SSH and writes reduced TSV files under `raw/`; those TSV files
are intentionally excluded from Git.

## Compared Systems

| ID | System | RTR sessions | Router-side validation data | Protocol/router changes |
|---|---|---:|---|---|
| R | Current RPKI baseline | 1 | One ordinary ROV table | None |
| A | Source-separated tables/sets | 1 | Three source-separated inputs | No RTR change; policy/config only in this prototype |
| B | Session-priority merge | 3 | One priority-aware merged table | Router change; no RTR change |
| C | RTR metadata priority | 1 | One priority-aware merged table | RTR PoC and router change |

For A/B/C, the first decisive level determines the action: priority 100
Invalid is denied, priority 50 Invalid is depreferred, and priority 10 Invalid
is tagged for monitoring. The action mapping is operator-configurable; these
values are the experiment profile, not protocol constants.

## Run

```sh
python3 scripts/run_full_roa_benchmark.py run --repetitions 3
```

The benchmark generates four OpenBGPD configurations, validates them with
`bgpd -n`, builds standard or metadata-bearing IPv4/IPv6 RTR payloads, and
replays the 250,000-route sample through each validation architecture. Each
timed configuration and validation run is repeated three times; summary values
use the median wall time and the maximum observed RSS.

The live six-route tests under `models/` remain the behavioral correctness
tests. This benchmark is an offline scale test of the same priority-selection
semantics and is not a packet-forwarding throughput measurement.

## Results

| Metric | ROA-only (R) | Model A | Model B | Model C |
|---|---:|---:|---:|---:|
| Validation records | 941,946 | 1,441,946 | 1,441,946 | 1,441,946 |
| Config + RTR payload | 21.47 MB | 38.09 MB | 32.65 MB | 32.65 MB |
| End-to-end median | 12.00 s | 17.50 s | 16.36 s | 16.41 s |
| ROV lookup for 250k routes | 2.12 s | 3.34 s | 2.30 s | 2.30 s |
| Peak simulation RSS | 490 MiB | 684 MiB | 643 MiB | 643 MiB |

All A/B/C runs produced identical validation states, decisive priorities, and
route actions. Relative to ROA-only ROV, the supplemental records reduced
NotFound from 83,469 to 73,746 routes. The added Invalid decisions were handled
according to the decisive level: 1,167 deny, 142 deprefer, and 817 audit-tag
actions.

See [`results/full-roa-analysis.md`](results/full-roa-analysis.md) for the
complete method, tables, figures, interpretation, and experimental boundaries.
Raw timing repetitions are retained in `results/config_parse_runs.jsonl` and
`results/validation_runs.jsonl`.

`End-to-end median` includes loading the input files, building validation
indexes, and validating the route sample. `ROV lookup` is the validation-only
portion after loading and index construction; it is not BGP convergence or
packet-forwarding throughput.
