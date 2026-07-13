# Model B Native OpenBGPD Prototype

This demo uses a modified OpenBGPD as the router prototype for Model B.

Unlike `priority-merge`, this demo does not pre-compile route decisions into
source-specific `origin-set` policy.  Instead, OpenBGPD itself is modified to:

- accept a local `priority` value under each `rtr` session;
- attach that priority to ROA/VRP records imported from the session;
- keep the decisive ROA priority in the route's validation state;
- allow policy such as `ovs invalid priority 100`;
- display the decisive OVS priority in `bgpctl show rib detail`.

RTR payloads are unchanged.  Priority is local router configuration associated
with each validation-data input/session.

## Run

From the repository root:

```sh
models/model-b-session-priority/native-openbgpd/scripts/start-mock-rtrs.sh
models/model-b-session-priority/native-openbgpd/scripts/start-bgpd.sh
models/model-b-session-priority/native-openbgpd/scripts/start-exabgp.sh
sleep 5
models/model-b-session-priority/native-openbgpd/scripts/collect-results.sh
```

Stop:

```sh
models/model-b-session-priority/native-openbgpd/scripts/stop-native-model-b.sh
```

## Expected Results

| Route | Expected decisive result | Expected router action |
| --- | --- | --- |
| `10.0.1.0/24` AS65010 | L1 valid, priority 100 | accept |
| `10.0.2.0/24` AS65021 | L1 invalid, priority 100 | deny |
| `10.0.3.0/24` AS65099 | L1 invalid, priority 100; L2 valid suppressed | deny |
| `10.0.4.0/24` AS65041 | L2 invalid, priority 50 | set localpref 50 |
| `10.0.5.0/24` AS65050 | L2 valid, priority 50; L3 invalid suppressed | accept |
| `10.0.6.0/24` AS65061 | L3 invalid, priority 10 | set large-community 65001:100:3 |

## Source Patch

The OpenBGPD source tree under `src/` is ignored by this demo repository, so the
router changes are also saved as a patch in `code/` for review and reuse.
