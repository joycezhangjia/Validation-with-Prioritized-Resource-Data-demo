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
- Live OpenBGPD evidence from `bgpctl show rib in`, `show rib`, and
  `show rib detail`.

## Important OpenBGPD Boundary

If authoritative RPKI data and supplemental data are both loaded into the same
OpenBGPD `roa-set`/RTR validation path, current OpenBGPD merges them into one
validation table and exposes only one OVS result. That does not preserve source
or priority context.

Therefore, this Model A experiment intentionally does not feed supplemental
data into the same `roa-set`. The supplemental input is kept separate and used
by policy in combination with the ordinary RPKI OVS result.

## Live OpenBGPD Demo

The `live/` directory contains a runnable OpenBGPD + ExaBGP demo:

- one OpenBGPD instance acting as the router under test;
- one ExaBGP peer injecting nine synthetic BGP updates;
- signed RPKI-style VRPs represented through OpenBGPD's existing `roa-set`;
- supplemental/local assertions represented through separated `origin-set`
  policy input.

The demo uses zero RTR payload changes.  On the 67 server, a demo-only
non-root startup patch is applied because the experiment account does not have
passwordless sudo.  That patch only bypasses root/chroot requirements for the
local lab process; it does not change validation or route-policy semantics.

Current live result:

- 9 routes are received from ExaBGP.
- 3 routes are authoritative RPKI `ovs invalid` and are rejected by policy.
- 6 routes remain in the main RIB.
- `192.0.3.0/24` is RPKI `not-found` but supplemental-invalid, so it remains
  accepted with `localpref 50` and large community `65000:100:20`.
- `203.0.114.0/24` is RPKI `valid` but supplemental-invalid, so it remains
  accepted and is marked with large community `65000:100:30`.

This is the key Model A evidence: authoritative RPKI Invalid is still a strong
reject signal, while lower-priority supplemental evidence can drive softer
local actions such as depreference or conflict marking without changing RTR.
