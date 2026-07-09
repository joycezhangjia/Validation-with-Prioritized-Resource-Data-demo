# Model A: No RTR Change / Source-Separated Policy

## Goal

Demonstrate that priority-safe validation can be prototyped without changing the RTR protocol and with minimal router changes.

## Router Inputs

- Authoritative RPKI VRPs via existing `roa-set` or RTR session.
- Supplemental/local data through a separated input, such as `origin-set`, `prefix-set`, local policy table, or a separate validation process.
- BGP route updates for test cases.

## Router Behavior To Demonstrate

- Standard RPKI OVS is preserved: Valid, Invalid, NotFound.
- Supplemental/local match results remain source-separated from signed RPKI data.
- Local policy maps validation context to actions:
  - RPKI Invalid -> reject/drop.
  - RPKI NotFound + supplemental Valid -> accept/monitor.
  - RPKI NotFound + supplemental Invalid -> deprefer/warn/monitor.
  - RPKI Valid + supplemental Invalid -> keep Valid and log conflict.
  - RPKI Invalid + supplemental Valid -> RPKI result wins; lower-priority override blocked.

## Evidence To Collect

- Example OpenBGPD configuration.
- Per-route validation result and final action.
- Counters for rejected, deprecated, monitored, conflicts, and blocked lower-priority overrides.
- A short note confirming RTR payload was not modified.
