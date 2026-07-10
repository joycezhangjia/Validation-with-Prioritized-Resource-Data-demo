# Model A Implementation Notes

Model A demonstrates a no-RTR-change deployment style.

The demo keeps two pieces of context separated:

1. Authoritative RPKI data, evaluated as ordinary OpenBGPD OVS.
2. Supplemental/local origin assertions, evaluated as a separate local input.

The Python script under `scripts/` runs the same policy semantics over a small
conflict matrix and generates an OpenBGPD policy snippet.  The generated snippet
uses existing OpenBGPD mechanisms:

- `ovs valid|invalid|not-found`
- `origin-set`
- `localpref`
- `large-community`

No RTR PDU field is modified in this model.  Supplemental data is deliberately
not loaded into the same `roa-set` as authoritative RPKI data, because current
OpenBGPD merges all VRPs into one validation view and would lose source context.

This is intentionally a source-separated local policy demo rather than a change
to global RPKI authorization semantics.

## Live Implementation

The live demo uses OpenBGPD and ExaBGP:

- OpenBGPD listens on `127.0.0.1:1179` with AS 65000.
- ExaBGP connects as AS 65001 and announces nine synthetic routes.
- The origin AS used for validation is the last AS in the AS_PATH.
- Authoritative RPKI-style data is configured as OpenBGPD `roa-set`.
- Supplemental data is configured as source-separated `origin-set` policy
  input.

Policy behavior:

- `ovs invalid` from authoritative RPKI is rejected.
- `ovs not-found` plus supplemental-valid is accepted and marked
  `65000:100:10`.
- `ovs not-found` plus supplemental-invalid is accepted with lower local
  preference and marked `65000:100:20`.
- `ovs valid` plus supplemental-invalid is accepted and marked `65000:100:30`
  as a visible conflict.

The demo currently uses a local `roa-set` rather than a live RTR cache.  This
keeps the live run small and deterministic while still exercising OpenBGPD's
native OVS and policy engine.  A follow-up variant can replace the local
`roa-set` with an RTR cache without changing the Model A policy semantics.
