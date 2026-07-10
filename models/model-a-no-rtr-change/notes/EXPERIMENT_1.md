# Experiment 1: Model A Without RTR Changes

## What This Experiment Verifies

This experiment verifies the Model A deployment idea:

> A router can preserve ordinary RPKI OVS semantics while using separated
> supplemental/local data to apply softer local actions such as depreference,
> warning, monitoring, or conflict logging.

The core evidence is the ability to distinguish these two cases:

1. Authoritative RPKI says `Invalid`: reject/drop.
2. RPKI says `NotFound`, but supplemental data flags a problem: deprefer/warn,
   not drop.

It also verifies that a lower-priority supplemental `Valid` does not silently
override an authoritative RPKI `Invalid`.

## Why Supplemental Data Is Not Loaded Into the Same `roa-set`

Current OpenBGPD merges local `roa-set` entries and RTR-provided VRPs into one
validation view. If supplemental data is loaded into that same path, the router
only exposes one OVS result and cannot tell whether an `Invalid` came from
signed RPKI data or supplemental data.

That behavior is exactly why Model A keeps sources separated:

- signed RPKI data -> ordinary `ovs`
- supplemental/local data -> separate local policy input

## How The Demo Represents Supplemental Invalid

OpenBGPD has native support for matching `origin-set` entries in filters.
For the demo, the script evaluates supplemental assertions against the test
routes and generates a source-separated `origin-set` for routes that are
invalid according to supplemental data.

This is a policy-level prototype, not a new RTR encoding. The generated
OpenBGPD snippet demonstrates how the action mapping can be expressed with
existing policy primitives.

## Evidence Files

- `results/model_a_summary.md`: counters and conflict matrix.
- `results/model_a_results.csv`: per-route RPKI result, supplemental result,
  final action, and evidence.
- `results/generated-openbgpd-policy.conf`: OpenBGPD policy snippet.
- `live/results/bgpctl-summary.txt`: live peer summary.
- `live/results/bgpctl-rib-in.txt`: all nine routes received from ExaBGP,
  including the three authoritative RPKI Invalid cases.
- `live/results/bgpctl-rib.txt`: accepted main RIB after policy.
- `live/results/bgpctl-rib-detail.txt`: accepted routes with localpref and
  large-community evidence.

## Interpretation

This experiment does not claim that unmodified OpenBGPD natively supports
multiple independent OVS results. Instead, it shows a low-disruption deployment
path using existing OVS plus separated local policy input. A router
implementation that already supports multiple validation tables could implement
the same Model A idea more directly.

## Live OpenBGPD Result

The live run starts OpenBGPD and ExaBGP on loopback.  ExaBGP announces nine
routes covering the 3 x 3 matrix of RPKI states and supplemental states.

Observed evidence:

- `show summary` reports the ExaBGP neighbor established and 9 prefixes
  received.
- `show rib in` shows all nine input routes: 3 `ovs valid`, 3 `ovs invalid`,
  and 3 `ovs not-found`.
- `show rib` shows six accepted routes.  The three authoritative RPKI
  `ovs invalid` routes are absent from the main RIB because of:
  `deny quick from group "injector" ovs invalid`.
- `192.0.3.0/24` is `ovs not-found` and supplemental-invalid.  It is accepted
  with `localpref 50` and large community `65000:100:20`, demonstrating a
  softer local action.
- `203.0.114.0/24` is `ovs valid` and supplemental-invalid.  It is accepted
  with large community `65000:100:30`, demonstrating conflict visibility
  without overriding signed RPKI semantics.

The live result therefore supports the Model A claim: no RTR payload change is
required to demonstrate priority-safe local handling when authoritative RPKI
validation and supplemental evidence are kept source-separated.
