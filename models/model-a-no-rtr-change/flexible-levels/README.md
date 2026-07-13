# Model A Flexible Levels Demo

This demo implements the OpenBGPD Model A prototype with operator-configured
levels and actions.

## Key Idea

OpenBGPD's native RTR/OVS path is used for the highest-priority validation
source.  Lower-priority sources are kept source-separated as generated
`origin-set` policy inputs.  The OpenBGPD import policy applies the
`on_invalid` action configured for the first level that determines an Invalid
result.

This is a policy-level Model A prototype.  It does not change RTR payloads and
does not change OpenBGPD's native OVS calculation.

## Configured Levels

The operator-facing configuration is:

`config/priority-policy.json`

It defines:

- Level 1: `rpki`, source via RTR, `on_invalid = deny`
- Level 2: `local-supplemental`, source via generated `origin-set`,
  `on_invalid = set localpref 50`
- Level 3: `ai-supplemental`, source via generated `origin-set`,
  `on_invalid = set large-community 65001:100:3`

The `on_invalid` actions are fully configurable in the generator.  Different
levels may use the same action or different actions.

## Generate and Run

```sh
cd /home/zj/prioritized-validation/demo
python3 models/model-a-no-rtr-change/flexible-levels/scripts/generate_model_a.py
./src/bgpd/bgpd -n -f models/model-a-no-rtr-change/flexible-levels/etc/bgpd-flexible-levels.conf
exabgp --validate models/model-a-no-rtr-change/flexible-levels/exabgp/flexible-levels-routes.conf

models/model-a-no-rtr-change/flexible-levels/scripts/start-mock-rtr.sh
models/model-a-no-rtr-change/flexible-levels/scripts/start-bgpd.sh
models/model-a-no-rtr-change/flexible-levels/scripts/start-exabgp.sh
sleep 8
models/model-a-no-rtr-change/flexible-levels/scripts/collect-results.sh
```

Stop:

```sh
models/model-a-no-rtr-change/flexible-levels/scripts/stop-flexible-levels.sh
```

## Expected Semantics

- If Level 1 is Invalid, the route is denied and lower levels do not override it.
- If Level 1 is NotFound and Level 2 is Invalid, the route is accepted with
  lower local preference.
- If Level 1 and Level 2 are NotFound and Level 3 is Invalid, the route is
  accepted and marked with the configured large community.
- If a higher-priority level is Valid, lower-priority Invalid evidence does not
  silently override it.
