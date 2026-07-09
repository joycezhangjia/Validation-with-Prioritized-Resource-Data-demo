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

## Interpretation

This experiment does not claim that unmodified OpenBGPD natively supports
multiple independent OVS results. Instead, it shows a low-disruption deployment
path using existing OVS plus separated local policy input. A router
implementation that already supports multiple validation tables could implement
the same Model A idea more directly.
