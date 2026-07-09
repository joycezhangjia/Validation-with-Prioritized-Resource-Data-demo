# Model A Demo Results

Model A keeps RTR payloads unchanged. Authoritative RPKI data produces the ordinary OVS result, while supplemental data is evaluated as a separated local input and mapped to local policy. The experiment does not claim that current OpenBGPD exposes multiple independent OVS results; instead it demonstrates source-separated policy using ordinary OVS plus supplemental local input.

## Counters

- `action_accept`: 2
- `action_accept_log_conflict`: 1
- `action_accept_monitor`: 1
- `action_deprefer_warn`: 1
- `action_normal_policy`: 1
- `action_reject`: 3
- `conflicts_detected`: 2
- `lower_priority_override_blocked`: 1
- `rpki_invalid`: 3
- `rpki_notfound`: 3
- `rpki_valid`: 3
- `supplemental_invalid`: 3
- `supplemental_notfound`: 3
- `supplemental_valid`: 3
- `total_routes`: 9

## Conflict Matrix

| Case | RPKI | Supplemental | Action | Reason |
| --- | --- | --- | --- | --- |
| `valid_valid` | Valid | Valid | `accept` | authoritative RPKI Valid |
| `valid_invalid` | Valid | Invalid | `accept_log_conflict` | authoritative RPKI Valid; supplemental conflict logged |
| `valid_notfound` | Valid | NotFound | `accept` | authoritative RPKI Valid |
| `invalid_valid` | Invalid | Valid | `reject` | authoritative RPKI Invalid; lower-priority Valid blocked |
| `invalid_invalid` | Invalid | Invalid | `reject` | authoritative RPKI Invalid |
| `invalid_notfound` | Invalid | NotFound | `reject` | authoritative RPKI Invalid |
| `notfound_valid` | NotFound | Valid | `accept_monitor` | RPKI NotFound; supplemental Valid used for local monitoring |
| `notfound_invalid` | NotFound | Invalid | `deprefer_warn` | RPKI NotFound; lower-priority supplemental Invalid is not a drop signal |
| `notfound_notfound` | NotFound | NotFound | `normal_policy` | no validation data matched |
