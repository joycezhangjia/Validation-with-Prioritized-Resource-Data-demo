# Small RTR Demo with Operator-Supplied VRPs

This experiment verifies Model A with a real RTR session, using an
operator-supplied JSON file as the authoritative small-scale data source.

## Data Path

1. `scripts/mock_rtr_cache.py` reads the operator-supplied JSON file.
2. The mock RTR cache serves four VRP/ROA entries as IPv4 Prefix PDUs.
3. OpenBGPD connects to the mock cache via `rtr 127.0.0.1 port 8323`.
4. ExaBGP injects five synthetic BGP routes into OpenBGPD.

The authoritative data is not loaded through a local `roa-set` in this demo.

## Test Cases

| Route | Origin AS | Expected authoritative OVS | Expected policy result |
| --- | ---: | --- | --- |
| `1.0.0.0/24` | 13335 | valid | accept |
| `1.0.4.0/24` | 38804 | invalid | reject |
| `1.0.5.0/24` | 64599 | invalid | reject, even though supplemental says valid |
| `1.0.6.0/24` | 38803 | valid | accept and mark conflict `65000:100:30` |
| `1.0.8.0/24` | 64550 | not-found | accept with `localpref 50` and `65000:100:20` |

## Run

From `/home/zj/prioritized-validation/demo`:

```sh
DATA=/path/to/operator-vrps.json \\
  models/model-a-no-rtr-change/rtr-small/scripts/start-mock-rtr.sh
models/model-a-no-rtr-change/rtr-small/scripts/start-bgpd.sh
models/model-a-no-rtr-change/rtr-small/scripts/start-exabgp.sh
sleep 8
models/model-a-no-rtr-change/rtr-small/scripts/collect-results.sh
```

Stop:

```sh
models/model-a-no-rtr-change/rtr-small/scripts/stop-rtr-small.sh
```

## Observed Result

The small RTR run succeeded with the operator-supplied input:

- `show rtr` reports the RTR neighbor `127.0.0.1:8323` as `established`.
- The mock RTR cache loads 4 IPv4 VRPs from the configured JSON file.
- ExaBGP injects 5 routes.
- `show rib in` shows 5 received routes:
  - `1.0.0.0/24` as `ovs valid`;
  - `1.0.4.0/24` as `ovs invalid`;
  - `1.0.5.0/24` as `ovs invalid`;
  - `1.0.6.0/24` as `ovs valid`;
  - `1.0.8.0/24` as `ovs not-found`.
- `show rib` contains 3 accepted routes:
  - `1.0.0.0/24`, normal RPKI valid;
  - `1.0.6.0/24`, RPKI valid plus supplemental-invalid conflict marker
    `65000:100:30`;
  - `1.0.8.0/24`, RPKI not-found plus supplemental-invalid, accepted with
    `localpref 50` and marker `65000:100:20`.

This verifies the first-step correctness goal with a real RTR session:
authoritative Invalid is still rejected, lower-priority supplemental evidence
does not override authoritative RPKI, and supplemental evidence can drive
softer local actions when RPKI is NotFound.
