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

## Runnable Demos

### Native OpenBGPD Prototype

```text
models/model-b-session-priority/native-openbgpd/
```

This is the main Model B router-modification demo.  It modifies OpenBGPD so
that the router itself preserves priority in the validation-data import path,
supports `rtr { priority N }`, matches policy with `ovs invalid priority N`,
and displays the decisive OVS priority in `bgpctl show rib detail`.

```sh
models/model-b-session-priority/native-openbgpd/scripts/start-mock-rtrs.sh
models/model-b-session-priority/native-openbgpd/scripts/start-bgpd.sh
models/model-b-session-priority/native-openbgpd/scripts/start-exabgp.sh
sleep 5
models/model-b-session-priority/native-openbgpd/scripts/collect-results.sh
```

### Generator Prototype

```text
models/model-b-session-priority/priority-merge/
```

This earlier prototype computes a priority-aware validation view outside the
router and compiles it into ordinary OpenBGPD policy.  It is useful for
explaining the semantics, but `native-openbgpd` is the better demo for router
implementation discussions.

```sh
python3 models/model-b-session-priority/priority-merge/scripts/generate_model_b.py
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
- Native OpenBGPD route behavior with priority-aware OVS and policy matching.
