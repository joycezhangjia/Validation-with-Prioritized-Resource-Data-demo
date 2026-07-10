# Small RTR Demo Result

## Input

Authoritative data source:

`/home/zj/prioritized-validation/cro_initial.json`

The mock RTR cache loaded four IPv4 VRPs:

- `1.0.0.0/24`, maxLength 24, AS13335
- `1.0.4.0/24`, maxLength 24, AS38803
- `1.0.5.0/24`, maxLength 24, AS38803
- `1.0.6.0/24`, maxLength 24, AS38803

## Live Evidence

`bgpctl show rtr`:

- RTR neighbor: `127.0.0.1`, port `8323`
- State: `established`
- Version: `1`
- Session ID: `67`
- Serial: `1`

`bgpctl show summary`:

- ExaBGP neighbor established
- 5 prefixes received

## Route Outcomes

| Route | Origin AS | OVS from RTR data | Final outcome |
| --- | ---: | --- | --- |
| `1.0.0.0/24` | 13335 | valid | accepted |
| `1.0.4.0/24` | 38804 | invalid | rejected |
| `1.0.5.0/24` | 64599 | invalid | rejected; supplemental-valid cannot override |
| `1.0.6.0/24` | 38803 | valid | accepted and marked `65000:100:30` |
| `1.0.8.0/24` | 64550 | not-found | accepted with `localpref 50` and `65000:100:20` |

## Conclusion

This verifies the small-scale correctness step using a real RTR session rather
than local `roa-set` input.  The result supports Model A's priority-safe
semantics: authoritative RPKI Invalid remains a reject signal, lower-priority
supplemental evidence cannot silently override it, and supplemental evidence can
drive softer local actions such as depreference or conflict marking.
