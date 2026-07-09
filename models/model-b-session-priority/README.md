# Model B: Session/Input-Configured Priority

## Goal

Prototype router-side priority-aware import and merge without changing RTR payloads.

## Router Inputs

- Multiple RTR sessions or validation-data inputs.
- Local configuration assigning each session/input a priority, for example:
  - session `rpki-authoritative`: priority 100
  - session `supplemental-irr`: priority 50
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
  - supplemental evidence present or absent
  - recommended action

## Evidence To Collect

- Comparison with Model A:
  - configuration line count
  - filter rule count
  - conflict-handling complexity
- Per-route merged validation output.
- Conflict-resolution logs and counters.
