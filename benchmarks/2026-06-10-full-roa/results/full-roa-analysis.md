# Full-ROA Benchmark Analysis

## Experiment

Data date: **2026-06-10**.

- BGP routes: **250,000** unique routes (**201,145 IPv4**, **48,855 IPv6**).
- L1 authoritative input: **941,946** ROA VRPs (**722,421 IPv4**, **219,525 IPv6**).
- L2 supplemental input: **250,000** operator-supplied records, sampled to the route AFI mix.
- L3 supplemental input: **250,000** IRR-derived records, sampled to the route AFI mix.
- Repetitions: **3** independent processes per model; tables below use median wall time and maximum observed RSS.

The source host was read only. The benchmark streamed the data into reduced TSV inputs on the experiment host. The full extraction manifest is in `../raw/manifest.json`.

## Architectures Compared

| ID | Architecture | RTR sessions | Router-side representation | Required changes |
|---|---|---:|---|---|
| R | Current ROA-only RPKI baseline | 1 | One ordinary ROV table | None |
| A | Source-separated lookup | 1 | One native ROV table plus two `origin-set` inputs | Policy/config only; no RTR change |
| B | Session-priority merge | 3 | One merged priority-aware table | Router change; no RTR change |
| C | RTR metadata priority | 1 | One merged priority-aware table | Router and RTR PoC change |

Model B assigns priority from local RTR-session configuration. Model C obtains the per-record priority from its experimental RTR payload. They intentionally share the same merged-table validation path after ingestion.

## Results

| Metric | ROA-only (R) | Model A | Model B | Model C |
|---|---:|---:|---:|---:|
| Validation records | 941,946 | 1,441,946 | 1,441,946 | 1,441,946 |
| OpenBGPD config | 448 B | 16.61 MB | 786 B | 632 B |
| `bgpd -n` parse median | 0.0040 s | 1.019 s | 0.0042 s | 0.0038 s |
| RTR payload | 21.47 MB | 21.47 MB | 32.65 MB | 32.65 MB |
| Config + payload | 21.47 MB | 38.09 MB | 32.65 MB | 32.65 MB |
| End-to-end simulation median | 12.00 s | 17.50 s | 16.36 s | 16.41 s |
| ROV lookup for 250k routes | 2.12 s | 3.34 s | 2.30 s | 2.30 s |
| Peak simulation RSS | 490 MiB | 684 MiB | 643 MiB | 643 MiB |

![Performance comparison](../../../docs/images/full-roa-performance.png)

## Validation Outcomes

| Result/action | ROA-only (R) | Models A/B/C |
|---|---:|---:|
| Valid | 165,364 | 174,128 |
| Invalid | 1,167 | 2,126 |
| NotFound | 83,469 | 73,746 |
| Deny | 1,167 | 1,167 |
| Deprefer | 0 | 142 |
| Audit tag | 0 | 817 |

![Validation outcomes](../../../docs/images/full-roa-validation-outcomes.png)

- A/B/C produced **identical state, decisive-priority, and route-action counts**.
- The supplemental inputs reduced NotFound by **9,723 routes** (11.6% of the ROA-only NotFound set; 3.89 percentage points of all routes).
- They added **8,764 Valid** and **959 Invalid** decisions. The additional Invalid decisions were not automatically treated alike: **142** triggered depreference and **817** triggered an audit tag, while the original **1,167** L1 Invalid decisions remained deny actions.

## Interpretation

1. **The framework changes policy expressiveness, not signed RPKI authority.** The L1 result remains decisive. Lower levels only act when higher levels are NotFound.
2. **The three deployment models are behaviorally equivalent in this test.** Live OpenBGPD tests and the scale assertion both produce the same actions for A/B/C.
3. **Costs move between components.** Model A keeps RTR and native ROV unchanged but creates a 16.61 MB policy configuration. Model B keeps RTR unchanged and uses three sessions. Model C returns to one session but requires metadata support at both ends.
4. **Merged lookup avoids repeated table walks.** Model B's lookup median is 31.2% lower than Model A's in this Python scale harness. B and C are nearly identical because they share the same post-ingestion representation.
5. **The added data volume matters when reading runtime.** A/B/C ingest 53.1% more validation records than the ROA-only baseline. Their end-to-end overhead is therefore not a pure cost of the priority field.

`End-to-end simulation` includes input loading, index construction, and route validation. `ROV lookup` isolates validation of the 250,000 routes after loading and index construction.

## Boundaries

- The six-route tests are live OpenBGPD correctness tests; this 250,000-route benchmark is an offline replay of the same origin-validation semantics.
- It measures load, index construction, and validation lookup, not packet forwarding, convergence under churn, or production RTR synchronization.
- Model C reuses a reserved PDU byte only as a PoC. It is not a standards-compliant extension.
- The priority values and actions are an experiment profile. Operators may configure other mappings.
