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

No RTR PDU field is modified in this model.

This is intentionally a source-separated local policy demo rather than a change
to global RPKI authorization semantics.
