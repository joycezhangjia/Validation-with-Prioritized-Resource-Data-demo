# Model A: No RTR Change / Source-Separated Policy

## Goal

Demonstrate the key Model A claim: priority-safe behavior can be prototyped
without changing the RTR protocol by keeping authoritative RPKI validation and
supplemental/local validation inputs source-separated.

The experiment is designed to show whether a router can apply different actions
to:

- routes invalidated by authoritative RPKI data, and
- routes flagged by lower-priority supplemental/local data.

In OpenBGPD, authoritative RPKI data continues to use the native `ovs`
validation result. Supplemental data is represented as separated local policy
input, rather than being merged into the same `roa-set`.

## Router Inputs

- Authoritative RPKI VRPs via existing `roa-set` or RTR session.
- Supplemental/local data through a separated input, such as `origin-set`,
  `prefix-set`, local policy table, or a separate validation process.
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

## Important OpenBGPD Boundary

If authoritative RPKI data and supplemental data are both loaded into the same
OpenBGPD `roa-set`/RTR validation path, current OpenBGPD merges them into one
validation table and exposes only one OVS result. That does not preserve source
or priority context.

Therefore, this Model A experiment intentionally does not feed supplemental
data into the same `roa-set`. The supplemental input is kept separate and used
by policy in combination with the ordinary RPKI OVS result.
