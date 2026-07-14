# Prioritized Routing Validation - OpenBGPD Hackathon Demo

This repository contains the IETF 126 Hackathon implementation for
[`draft-zhang-sidrops-prioritized-route-validation-02`](https://datatracker.ietf.org/doc/draft-zhang-sidrops-prioritized-route-validation/).
It demonstrates how an operator can apply different routing actions to
validation results decided by differently prioritized validation inputs.

The project implements three deployment models on an OpenBGPD prototype,
checks all three against the same six-route live test, and compares them with a
current ROA-only RPKI baseline using IPv4 and IPv6 data from 2026-06-10.

The experiments establish two complementary results. First, all three models
produce the same priority-safe route decisions in a live OpenBGPD test. Second,
the full-scale replay shows where each architecture pays its cost: Model A keeps
RTR and native ROV unchanged but grows source-separated configuration; Model B
keeps RTR unchanged but adds router-side session priority and merge logic; Model
C returns to one mixed-priority RTR session but requires protocol metadata.

> The source-to-priority and priority-to-action mappings are operator policy.
> The demo uses RPKI-like, local supplemental, and AI/IRR-like inputs as a
> concrete example; it does not hard-code a particular source to a particular
> priority or action.

![Operator-configured priority and action flow](docs/images/priority-policy.png)

## Status

- Model A: implemented and tested with live OpenBGPD and ExaBGP.
- Model B: implemented by modifying OpenBGPD while keeping RTR payloads unchanged.
- Model C: implemented as an RTR metadata proof of concept (PoC).
- Shared live test: 6 routes, 3 validation levels, and conflict cases.
- Full-ROA benchmark: 250,000 routes, all 941,946 ROA VRPs, and two
  supplemental inputs of 250,000 records each.
- Baseline comparison: ordinary ROA-only ROV versus Models A/B/C.
- Repeated measurements: three independent runs per model, including IPv4 and
  IPv6 data.

The implementation is currently published on the repository's `master` branch:

<https://github.com/joycezhangjia/Validation-with-Prioritized-Resource-Data-demo/tree/master>

## Core Semantics

The prototype evaluates validation inputs from the highest configured priority
to the lowest:

1. A decisive `Valid` or `Invalid` result at a higher level stops lower levels
   from silently changing the decision.
2. `NotFound` continues to the next configured level.
3. The level that produces the decisive `Invalid` selects the operator-configured
   action.
4. Different levels may use the same action or different actions.

The test configuration uses:

| Level | Example input | Priority | Example action for decisive Invalid |
| --- | --- | ---: | --- |
| L1 | RPKI-like validation data | 100 | `deny` |
| L2 | Local supplemental data | 50 | `set localpref 50` |
| L3 | AI/IRR-like supplemental data | 10 | `set large-community 65001:100:3` |

These values are examples. An operator could assign another trusted local input
to L1, assign the same action to several levels, or select different policy
actions entirely.

## Three Implemented Models

![Model A, B, and C implementation comparison](docs/images/model-comparison.png)

| Dimension | Model A | Model B | Model C |
| --- | --- | --- | --- |
| Priority location | Source-separated policy inputs | Local RTR session configuration | Per-VRP RTR metadata |
| RTR protocol | Unchanged | Unchanged | Changed in this PoC |
| Router core | Native ROV unchanged | Priority-aware ROV, filter, and show paths | Model B plus metadata parsing |
| Validation inputs | 1 native ROV table + 2 generated `origin-set`s | 3 ordinary RTR sessions merged into 1 table | 1 mixed-priority RTR session and 1 merged table |
| Main trade-off | Lowest disruption; configuration grows with supplemental data | Better native visibility; router implementation work | Per-object flexibility; protocol and interoperability work |

### Model A - Existing RTR and OpenBGPD ROV

Location:
[`models/model-a-no-rtr-change/flexible-levels`](models/model-a-no-rtr-change/flexible-levels)

Model A does not change RTR payloads or OpenBGPD's native OVS calculation.

- L1 is imported through one ordinary RTR session on `127.0.0.1:8324`.
- L2 and L3 remain source-separated and are compiled into generated
  `origin-set` policy inputs.
- OpenBGPD policy first processes native L1 OVS. An L1 `NotFound` allows the
  route to continue to L2/L3 policy checks.
- The operator-facing mapping is stored in
  [`config/priority-policy.json`](models/model-a-no-rtr-change/flexible-levels/config/priority-policy.json).

Observed conclusion: priority-safe actions can be expressed without changing
RTR or native OpenBGPD ROV. The cost is weaker native visibility for L2/L3 and
configuration growth when supplemental datasets become large.

### Model B - Router-Local RTR Session Priority

Location:
[`models/model-b-session-priority/native-openbgpd`](models/model-b-session-priority/native-openbgpd)

Model B keeps ordinary RTR Prefix PDUs but modifies OpenBGPD to preserve a
locally configured priority for each RTR session/input.

Substantive router changes:

- Add `priority N` under each `rtr` session.
- Store the session priority on imported ROA/VRP records.
- Return both validation state and decisive priority from ROV.
- Select the highest-priority covering evidence before lower-priority evidence.
- Preserve decisive priority in the RIB and filter state.
- Match policy such as `ovs invalid priority 100`.
- Display priority in `bgpctl show rtr` and `bgpctl show rib detail`.

The live test uses three ordinary RTR sessions:

| Session | Port | Local priority | Example input |
| --- | ---: | ---: | --- |
| L1 | 8331 | 100 | RPKI-like |
| L2 | 8332 | 50 | Local supplemental |
| L3 | 8333 | 10 | AI/IRR-like |

Modified OpenBGPD source snapshots are stored under
[`code/modified-openbgpd-files`](models/model-b-session-priority/native-openbgpd/code/modified-openbgpd-files).
They can be copied over an OpenBGPD source tree with the same layout and built
normally.

### Model C - Per-VRP RTR Metadata PoC

Location:
[`models/model-c-rtr-metadata/rtr-metadata`](models/model-c-rtr-metadata/rtr-metadata)

Model C builds on Model B and carries priority with each VRP in one RTR stream.
For the PoC, the mock cache and router reuse the reserved `zero` byte in the
IPv4/IPv6 Prefix PDU:

- `0`: no per-object value; fall back to the local session priority.
- `1..255`: per-VRP priority supplied by the cache.

The test uses one RTR session on `127.0.0.1:8341`, carrying eight VRPs with
priorities 100, 50, and 10. The router receives one mixed-priority validation
table and applies the same priority-aware ROV and policy logic as Model B.

This is a protocol-change PoC, not a standards-compliant RTR extension. A real
design would need an explicit capability/versioning mechanism, compatibility
rules for old caches and routers, and an interoperable metadata definition.

The additional Model C source change is stored under
[`code/modified-openbgpd-files`](models/model-c-rtr-metadata/rtr-metadata/code/modified-openbgpd-files).

## Shared Live Correctness Test

ExaBGP injects six BGP routes into OpenBGPD. The validation inputs deliberately
cover both ordinary results and conflicting evidence.

| Route | Constructed evidence | Decisive result | Expected and observed action |
| --- | --- | --- | --- |
| `10.0.1.0/24` AS65010 | L1 Valid | L1 Valid | accept |
| `10.0.2.0/24` AS65021 | L1 Invalid | L1 Invalid | deny |
| `10.0.3.0/24` AS65099 | L1 Invalid + L2 Valid | L1 Invalid | deny; L2 cannot override L1 |
| `10.0.4.0/24` AS65041 | L1 NotFound + L2 Invalid | L2 Invalid | accept with `localpref 50` |
| `10.0.5.0/24` AS65050 | L2 Valid + L3 Invalid | L2 Valid | accept; L3 cannot override L2 |
| `10.0.6.0/24` AS65061 | L1/L2 NotFound + L3 Invalid | L3 Invalid | accept with `large-community 65001:100:3` |

![Observed OpenBGPD results for the shared six-route test](docs/images/live-results.png)

### Observed Result

- OpenBGPD received 6 routes from ExaBGP.
- 4 routes entered the Loc-RIB.
- 2 L1-Invalid routes were denied and were absent from the Loc-RIB.
- `10.0.4.0/24` was accepted with `localpref 50`.
- `10.0.6.0/24` was accepted with large community `65001:100:3`.
- Model B/C displayed the decisive value directly, for example
  `ovs invalid, priority 50`, in `bgpctl show rib detail`.
- Model A produced the same route actions through source-separated policy inputs.

Detailed captured outputs:

- [Model A result summary](models/model-a-no-rtr-change/flexible-levels/results/flexible-levels-summary.md)
- [Model B result summary](models/model-b-session-priority/native-openbgpd/results/native-model-b-observed-summary.md)
- [Model C result summary](models/model-c-rtr-metadata/rtr-metadata/results/model-c-observed-summary.md)

## Full-ROA Benchmark and Current-RPKI Baseline

Location:
[`benchmarks/2026-06-10-full-roa`](benchmarks/2026-06-10-full-roa)

The final scale experiment uses read-only source data dated 2026-06-10:

- 250,000 unique BGP routes: 201,145 IPv4 and 48,855 IPv6.
- All 941,946 ROA VRPs: 722,421 IPv4 and 219,525 IPv6.
- 250,000 operator-supplied supplemental records.
- 250,000 IRR-derived supplemental records.
- Three independent timed processes per model; reported time is the median and
  memory is the maximum observed RSS.

The `R` baseline loads only the full ROA set and performs ordinary ROV. Models
A/B/C all load the same 1,441,946 validation records and use the same priority
and action profile. The benchmark generates and parses real OpenBGPD configs,
builds standard or metadata-bearing RTR payloads, and performs an offline
250,000-route replay of the implemented validation semantics.

![Full-ROA performance comparison](docs/images/full-roa-performance.png)

### Performance Results

| Metric | ROA-only (R) | Model A | Model B | Model C |
| --- | ---: | ---: | ---: | ---: |
| Validation records | 941,946 | 1,441,946 | 1,441,946 | 1,441,946 |
| OpenBGPD config | 448 B | 16.61 MB | 786 B | 632 B |
| `bgpd -n` parse median | 0.0040 s | 1.019 s | 0.0042 s | 0.0038 s |
| RTR payload | 21.47 MB | 21.47 MB | 32.65 MB | 32.65 MB |
| Config + payload | 21.47 MB | 38.09 MB | 32.65 MB | 32.65 MB |
| End-to-end simulation median | 12.00 s | 17.50 s | 16.36 s | 16.41 s |
| ROV lookup for 250k routes | 2.12 s | 3.34 s | 2.30 s | 2.30 s |
| Peak simulation RSS | 490 MiB | 684 MiB | 643 MiB | 643 MiB |

Models A/B/C ingest 53.1% more validation records than the ROA-only baseline.
Their end-to-end times increase by 36.3% to 45.8%; this includes loading and
indexing the extra records and is not a pure cost of the priority field.
The ROV lookup row isolates route validation after loading and index
construction. It shows that Model A is the lowest-change option, not the
fastest option: its source-separated lookups take 3.34 s, while the merged
priority-aware representation used by B/C takes about 2.30 s.

![Full-ROA validation outcomes](docs/images/full-roa-validation-outcomes.png)

### Validation and Policy Results

| Result/action | ROA-only (R) | Models A/B/C |
| --- | ---: | ---: |
| Valid | 165,364 | 174,128 |
| Invalid | 1,167 | 2,126 |
| NotFound | 83,469 | 73,746 |
| Deny | 1,167 | 1,167 |
| Deprefer | 0 | 142 |
| Audit tag | 0 | 817 |

All three prioritized models produced identical validation states, decisive
priorities, and actions. Supplemental data reduced NotFound by 9,723 routes
(11.6% of the baseline NotFound set). The 959 additional Invalid decisions did
not become unconditional drops: 142 were depreferred and 817 were tagged for
audit, while the original 1,167 L1 Invalid decisions remained deny actions.

### Architectural Interpretation

- Model A requires no RTR change and leaves native ROV intact, but its two
  supplemental `origin-set`s produce a 16.61 MB configuration and repeated
  source-separated lookups.
- Model B keeps standard RTR payloads and compact config, but modifies the
  router and uses three RTR sessions. Its merged-table lookup median was 31.3%
  below Model A's in this harness.
- Model C has nearly the same runtime and memory as Model B because both use the
  same merged router representation. Its distinguishing cost is protocol and
  interoperability work, not route-lookup computation.

The complete analysis is in
[`results/full-roa-analysis.md`](benchmarks/2026-06-10-full-roa/results/full-roa-analysis.md),
with raw repetitions in `config_parse_runs.jsonl` and `validation_runs.jsonl`.
The earlier IPv4-only multi-scale experiment remains under
[`benchmarks/2026-06-10-scale`](benchmarks/2026-06-10-scale) as a historical
scaling reference.

## Running the Live Demos

The following commands are the tested sequence on the benchmark host. Run one
model at a time from the repository root.

### Model A

```sh
python3 models/model-a-no-rtr-change/flexible-levels/scripts/generate_model_a.py
models/model-a-no-rtr-change/flexible-levels/scripts/start-mock-rtr.sh
sleep 2
models/model-a-no-rtr-change/flexible-levels/scripts/start-bgpd.sh
sleep 3
models/model-a-no-rtr-change/flexible-levels/scripts/start-exabgp.sh
sleep 8
models/model-a-no-rtr-change/flexible-levels/scripts/collect-results.sh
models/model-a-no-rtr-change/flexible-levels/scripts/stop-flexible-levels.sh
```

### Model B

```sh
models/model-b-session-priority/native-openbgpd/scripts/start-mock-rtrs.sh
sleep 2
models/model-b-session-priority/native-openbgpd/scripts/start-bgpd.sh
sleep 3
models/model-b-session-priority/native-openbgpd/scripts/start-exabgp.sh
sleep 8
models/model-b-session-priority/native-openbgpd/scripts/collect-results.sh
models/model-b-session-priority/native-openbgpd/scripts/stop-native-model-b.sh
```

### Model C

```sh
models/model-c-rtr-metadata/rtr-metadata/scripts/start-mock-rtr.sh
sleep 2
models/model-c-rtr-metadata/rtr-metadata/scripts/start-bgpd.sh
sleep 3
models/model-c-rtr-metadata/rtr-metadata/scripts/start-exabgp.sh
sleep 8
models/model-c-rtr-metadata/rtr-metadata/scripts/collect-results.sh
models/model-c-rtr-metadata/rtr-metadata/scripts/stop-model-c.sh
```

The current demo configs were generated for
`/home/zj/prioritized-validation/demo`. If the repository is cloned elsewhere,
update the configured socket paths and use the `ROOT` environment variable where
the scripts support it.

Required runtime components include a built OpenBGPD tree, Python 3, ExaBGP,
and standard shell utilities. See the model-specific READMEs and OpenBGPD's
[`INSTALL`](INSTALL) file for details.

## Re-running the Full-ROA Benchmark

The generated reports are committed, but the large raw TSV samples and generated
payload/config artifacts are intentionally ignored by Git.

Place `bgp_routes.tsv`, `roa-full.tsv`, `operator-supplemental.tsv`, and
`irr.tsv` under `benchmarks/2026-06-10-full-roa/raw/` and run:

```sh
python3 benchmarks/2026-06-10-full-roa/scripts/run_full_roa_benchmark.py run --repetitions 3
python3 benchmarks/2026-06-10-full-roa/scripts/write_full_roa_report.py
```

See the benchmark
[`README.md`](benchmarks/2026-06-10-full-roa/README.md) and
[`raw/manifest.json`](benchmarks/2026-06-10-full-roa/raw/manifest.json) for the
expected data description.

## Repository Layout

```text
models/
  model-a-no-rtr-change/
  model-b-session-priority/
  model-c-rtr-metadata/
benchmarks/
  2026-06-10-full-roa/
  2026-06-10-scale/
shared/
  validation data and common test artifacts
docs/images/
  figures used in this README
```

## Experimental Boundaries

- The six-route test is a controlled correctness test, not an operator production
  deployment.
- The 250k validation test is an offline simulation, not full live BGP replay
  or packet-forwarding throughput measurement.
- Model C's reserved-byte encoding is only a PoC and is not interoperable with
  ordinary RTR implementations as a standardized extension.
- The demo priority values and source labels are illustrative operator policy.
- The final full-ROA benchmark includes IPv4 and IPv6. The older multi-scale
  benchmark is IPv4 only.

## Base Project and License

This work is based on
[`openbgpd-portable/openbgpd-portable`](https://github.com/openbgpd-portable/openbgpd-portable).
OpenBGPD project information is available at <https://www.openbgpd.org/>.
See [`LICENSE`](LICENSE) and the retained upstream files for applicable terms and
attribution.
