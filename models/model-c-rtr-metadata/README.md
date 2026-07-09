# Model C: RTR Metadata / Tagging Extension

## Goal

Keep a separate protocol-extension proof-of-concept track for explicit priority/provenance metadata carried with validation data.

## Router Inputs

- RTR data carrying priority, provenance, or equivalent tags per validation object.
- BGP route updates for test cases.

## Router Behavior To Prototype

- Negotiate or otherwise identify metadata-capable RTR input.
- Parse priority/provenance metadata.
- Store metadata with validation data.
- Expose metadata to validation result, policy, logs, or control-plane output.

## Scope Boundary

This track is not the baseline demo. It changes protocol behavior and may require version/capability negotiation and compatibility handling. Use it only as an optional PoC or future-work demonstration.

## Evidence To Collect

- Clear description of protocol changes.
- Compatibility behavior when the peer does not support metadata.
- Comparison with Model A/B implementation cost.
