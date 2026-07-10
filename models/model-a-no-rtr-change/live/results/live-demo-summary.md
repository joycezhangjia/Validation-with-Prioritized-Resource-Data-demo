# Live OpenBGPD Result Summary

## Setup

- Router under test: OpenBGPD AS 65000.
- Route injector: ExaBGP AS 65001.
- Transport: loopback BGP session on `127.0.0.1:1179`.
- Authoritative validation input: OpenBGPD `roa-set`.
- Supplemental/local input: OpenBGPD `origin-set`.
- RTR payload changes: none.

## Observed Result

OpenBGPD received 9 synthetic routes from ExaBGP:

- 3 routes with `ovs valid`;
- 3 routes with `ovs invalid`;
- 3 routes with `ovs not-found`.

After policy, the main RIB contains 6 routes:

- all 3 `ovs valid` routes are accepted;
- all 3 `ovs invalid` routes are rejected;
- all 3 `ovs not-found` routes are accepted, with differentiated local policy
  where supplemental evidence applies.

Important per-route evidence:

- `198.51.100.0/24`, `198.51.101.0/24`, and `198.51.102.0/24` are visible in
  `show rib in` as `ovs invalid` but are absent from `show rib`.
- `192.0.3.0/24` is `ovs not-found` and supplemental-invalid.  It is present
  in `show rib detail` with `localpref 50` and large community
  `65000:100:20`.
- `203.0.114.0/24` is `ovs valid` and supplemental-invalid.  It is present in
  `show rib detail` with large community `65000:100:30`, showing conflict
  visibility without downgrading signed RPKI validity.

## Conclusion

The live demo supports the Model A claim: a router can preserve ordinary RPKI
OVS semantics and still use lower-priority supplemental evidence for local
actions such as depreference or conflict marking, without changing RTR payloads.
