# Model B: Session/Input-Configured Priority

## Goal

Prototype router-side priority-aware import and merge without changing RTR
payloads.

In Model B, different validation-data inputs are assigned local priorities by
router configuration.  The router/import side preserves source identity,
priority, and provenance while building a single priority-aware local validation
view.  The resulting view is not a flattened ordinary VRP table: it must still
record which input decided a route, which lower-priority evidence was
suppressed, and which local action is associated with the decisive level.

## Runnable Demo

The aligned small-data demo is under:

```text
models/model-b-session-priority/priority-merge/
```

Run it from the repository root:

```sh
python3 models/model-b-session-priority/priority-merge/scripts/generate_model_b.py
models/model-b-session-priority/priority-merge/scripts/start-bgpd.sh
models/model-b-session-priority/priority-merge/scripts/start-exabgp.sh
sleep 3
models/model-b-session-priority/priority-merge/scripts/collect-results.sh
```

## Router Inputs

- Multiple RTR sessions or validation-data inputs.
- Local configuration assigning each session/input a priority, for example:
  - `rpki`: priority 100
  - `local-supplemental`: priority 50
  - `ai-supplemental`: priority 10
- BGP route updates for test cases.

## Router Behavior To Prototype

- Preserve source/session identity during import.
- Attach locally configured priority to imported validation data.
- Merge multiple validation inputs into one priority-aware local validation view.
- Expose enough context for policy, logs, or `bgpctl` output:
  - standard validation state
  - selected priority
  - selected source/session
  - conflict flag
  - suppressed lower-priority evidence
  - local action associated with the decisive level

## Evidence To Collect

- Comparison with Model A:
  - Model A expresses priority through source-separated policy.
  - Model B centralizes priority handling in the router/import merge stage.
- Per-route merged validation output.
- Conflict-resolution logs and counters.
- Observed OpenBGPD route behavior after the priority-aware view is compiled
  into ordinary policy for this prototype.
