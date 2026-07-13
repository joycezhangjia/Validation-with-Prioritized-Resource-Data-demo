# Model B: Router-Side Priority-Aware Merge

This demo prototypes Model B for the prioritized validation draft.

Model B keeps RTR payloads unchanged, but the router/import side preserves the
local priority and provenance associated with each validation input.  The router
then builds one priority-aware validation view.  That view is not a flattened
ordinary VRP table: it records which level decides the route, which lower-level
evidence is suppressed, and which local action should be applied.

## Inputs

The demo uses the same small test corpus as Model A:

| Level | Source | Meaning | on-invalid |
| ---: | --- | --- | --- |
| 1 | `rpki` | high-priority RPKI-style data | deny |
| 2 | `local-supplemental` | operator/local supplemental data | set localpref 50 |
| 3 | `ai-supplemental` | lower-priority inferred data | set large-community 65001:100:3 |

The important difference from Model A is where the priority logic lives:

- Model A keeps validation inputs source-separated and expresses priority in
  router policy.
- Model B imports multiple inputs into a priority-aware local validation view
  before route policy is applied.

## Run

From the repository root:

```sh
python3 models/model-b-session-priority/priority-merge/scripts/generate_model_b.py
models/model-b-session-priority/priority-merge/scripts/start-bgpd.sh
models/model-b-session-priority/priority-merge/scripts/start-exabgp.sh
sleep 3
models/model-b-session-priority/priority-merge/scripts/collect-results.sh
```

Stop the demo:

```sh
models/model-b-session-priority/priority-merge/scripts/stop-priority-merge.sh
```

## Key Outputs

- `generated/priority-validation-view.json`: per-route priority-aware validation
  view with selected and suppressed evidence.
- `generated/object-merge-report.json`: input-object-level conflict summary.
- `generated/route-decision-summary.md`: readable expected-result table.
- `results/bgpctl-rib*.txt`: OpenBGPD observed route behavior.

## Interpretation

This prototype compiles the priority-aware validation view into ordinary
OpenBGPD policy constructs so that the behavior can be executed without RTR
payload changes.  A native OpenBGPD implementation would move the merge logic
from this generator into the router validation-data import path and expose the
retained priority/provenance to policy, logging, and `bgpctl`.
