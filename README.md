# Prioritized Routing Validation - OpenBGPD Hackathon Demo

This repository contains the IETF 126 Hackathon implementation for
[`draft-zhang-sidrops-prioritized-route-validation-02`](https://datatracker.ietf.org/doc/draft-zhang-sidrops-prioritized-route-validation/).
It demonstrates how an operator can apply different routing actions to
validation results decided by differently prioritized validation inputs.

The project implements three deployment models on an OpenBGPD prototype,
checks all three against the same six-route live test, and compares their
scaling behavior with IPv4 data from 2026-06-10.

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
- Scale benchmark: 1k, 10k, 50k, 100k, and 250k IPv4 routes.
- Latest benchmark commit before this README: `51b3b92`.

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
| Validation inputs | 1 RTR session + 2 generated `origin-set`s | 3 ordinary RTR sessions | 1 mixed-priority RTR session |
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

## Scale Benchmark

Location:
[`benchmarks/2026-06-10-scale`](benchmarks/2026-06-10-scale)

The benchmark uses read-only source data dated 2026-06-10 and samples IPv4
inputs for five scale points: 1k, 10k, 50k, 100k, and 250k.

At the largest point, the benchmark uses:

- 250,000 BGP routes.
- 250,000 L1 validation objects.
- 250,000 L2 validation objects.
- 250,000 L3 validation objects.
- The same route sample and validation samples for Models A, B, and C.

Measured dimensions:

- Generated OpenBGPD configuration size.
- `bgpd -n` configuration parse time and RSS.
- RTR-like payload size.
- Offline priority-safe prefix-covering validation time and RSS.

The six-route demo establishes live OpenBGPD behavior. The large-scale route
validation measurement is an offline simulation designed to isolate scaling
costs; it is not a 250,000-route ExaBGP replay.

![Scale benchmark results](docs/images/scale-benchmark.png)

### 250k Results

| Metric | Model A | Model B | Model C |
| --- | ---: | ---: | ---: |
| OpenBGPD config | 15.39 MB | 787 B | 632 B |
| `bgpd -n` parse time | 1.019 s | 0.003 s | 0.004 s |
| Config parse RSS | 39.0 MB | 1.6 MB | 1.6 MB |
| RTR-like payload | 4.77 MB | 14.24 MB | 14.24 MB |
| Validation time | 14.00 s | 13.91 s | 13.95 s |

Validation output at 250k routes:

| Result/action | Count |
| --- | ---: |
| Valid | 95,569 |
| Invalid | 4,701 |
| Unknown/NotFound | 149,730 |
| Deny | 396 |
| Deprefer | 2,124 |
| Audit tag | 2,181 |
| Accept without an Invalid-triggered action | 245,299 |

### Interpretation

- The validation computation is effectively the same across A/B/C because the
  three models implement the same priority-safe decision semantics.
- Model A avoids router-core and RTR changes but moves L2/L3 scale into router
  policy/configuration.
- Model B keeps RTR payloads unchanged and avoids configuration growth, but the
  router must preserve priority through ROV, policy, and operational display.
- Model C has runtime behavior similar to Model B while allowing per-object
  priority, at the cost of RTR compatibility and standardization work.

The complete numbers are in
[`results/summary.csv`](benchmarks/2026-06-10-scale/results/summary.csv) and the
written analysis is in
[`results/scale-analysis.md`](benchmarks/2026-06-10-scale/results/scale-analysis.md).

## Running the Live Demos

The following commands are the tested sequence on the benchmark host. Run one
model at a time from the repository root.

### Model A

```sh
python3 models/model-a-no-rtr-change/flexible-levels/scripts/generate_model_a.py
models/model-a-no-rtr-change/flexible-levels/scripts/start-mock-rtr.sh
models/model-a-no-rtr-change/flexible-levels/scripts/start-bgpd.sh
models/model-a-no-rtr-change/flexible-levels/scripts/start-exabgp.sh
sleep 8
models/model-a-no-rtr-change/flexible-levels/scripts/collect-results.sh
models/model-a-no-rtr-change/flexible-levels/scripts/stop-flexible-levels.sh
```

### Model B

```sh
models/model-b-session-priority/native-openbgpd/scripts/start-mock-rtrs.sh
models/model-b-session-priority/native-openbgpd/scripts/start-bgpd.sh
models/model-b-session-priority/native-openbgpd/scripts/start-exabgp.sh
sleep 8
models/model-b-session-priority/native-openbgpd/scripts/collect-results.sh
models/model-b-session-priority/native-openbgpd/scripts/stop-native-model-b.sh
```

### Model C

```sh
models/model-c-rtr-metadata/rtr-metadata/scripts/start-mock-rtr.sh
models/model-c-rtr-metadata/rtr-metadata/scripts/start-bgpd.sh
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

## Re-running the Scale Benchmark

The generated reports are committed, but the large raw TSV samples and generated
payload/config artifacts are intentionally ignored by Git.

Place compatible files under `benchmarks/2026-06-10-scale/raw/` and run:

```sh
python3 benchmarks/2026-06-10-scale/scripts/run_scale_benchmark.py
python3 benchmarks/2026-06-10-scale/scripts/write_scale_report.py
```

See the benchmark
[`README.md`](benchmarks/2026-06-10-scale/README.md) and
[`raw/manifest.json`](benchmarks/2026-06-10-scale/raw/manifest.json) for the
expected data description.

## Repository Layout

```text
models/
  model-a-no-rtr-change/
  model-b-session-priority/
  model-c-rtr-metadata/
benchmarks/
  2026-06-10-scale/
shared/
  validation data and common test artifacts
docs/images/
  figures used in this README
```

## Experimental Boundaries

- The six-route test is a controlled correctness test, not an operator production
  deployment.
- The 250k validation test is an offline simulation, not full live BGP replay.
- Model C's reserved-byte encoding is only a PoC and is not interoperable with
  ordinary RTR implementations as a standardized extension.
- The demo priority values and source labels are illustrative operator policy.
- IPv6 is not included in the first scale benchmark.

## Base Project and License

This work is based on
[`openbgpd-portable/openbgpd-portable`](https://github.com/openbgpd-portable/openbgpd-portable).
OpenBGPD project information is available at <https://www.openbgpd.org/>.
See [`LICENSE`](LICENSE) and the retained upstream files for applicable terms and
attribution.
