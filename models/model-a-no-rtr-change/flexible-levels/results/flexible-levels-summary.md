# Flexible Levels Live Result

## Operator Configuration

The demo uses `config/priority-policy.json` to define three levels:

| Level | Source | Input | on-invalid |
| ---: | --- | --- | --- |
| 1 | RPKI | RTR session | deny |
| 2 | local supplemental data | generated origin-set | set localpref 50 |
| 3 | AI supplemental data | generated origin-set | set large-community 65001:100:3 |

## Generated Router Inputs

- One RTR session: `127.0.0.1:8324`.
- Level 1 sends 3 VRPs through RTR.
- Level 2 creates one generated invalid origin-set entry for the test routes:
  `10.0.4.0/24 source-as 65041`.
- Level 3 creates one generated invalid origin-set entry for the test routes:
  `10.0.6.0/24 source-as 65061`.
- ExaBGP injects 6 BGP routes.

## Observed Result

`bgpctl show rtr` reports the RTR cache as established.

`bgpctl show rib in` shows 6 received routes:

- `10.0.1.0/24`: L1 OVS valid.
- `10.0.2.0/24`: L1 OVS invalid.
- `10.0.3.0/24`: L1 OVS invalid, even though L2 has a matching valid assertion.
- `10.0.4.0/24`: L1 OVS not-found, L2 invalid.
- `10.0.5.0/24`: L1 OVS not-found, L2 valid.  L3 invalid is not allowed to override it.
- `10.0.6.0/24`: L1 and L2 not-found, L3 invalid.

`bgpctl show rib` shows 4 accepted routes:

- `10.0.1.0/24`: accepted normally.
- `10.0.4.0/24`: accepted with `localpref 50`.
- `10.0.5.0/24`: accepted normally.
- `10.0.6.0/24`: accepted and marked with large community `65001:100:3`.

The two L1-invalid routes, `10.0.2.0/24` and `10.0.3.0/24`, are absent from the
Loc-RIB.

## Conclusion

This verifies the Model A policy-level implementation on OpenBGPD:

- RTR payloads are unchanged.
- OpenBGPD's native OVS logic is unchanged.
- Lower-priority sources are represented as source-separated origin-set inputs.
- The first level that determines an Invalid result selects the configured
  action.
- Higher-priority Valid or Invalid results stop lower-priority sources from
  silently changing the route.
