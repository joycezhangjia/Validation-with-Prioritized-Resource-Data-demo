# Model A Flexible Levels Summary

## Configured Levels

| Level | Source | Input | on-invalid |
| ---: | --- | --- | --- |
| 1 | rpki | rtr | `{"action": "deny"}` |
| 2 | local-supplemental | origin-set | `{"action": "set-localpref", "localpref": 50}` |
| 3 | ai-supplemental | origin-set | `{"action": "set-large-community", "large_community": "65001:100:3"}` |

## Expected Route Outcomes

| Route | Origin AS | Level results | Final action |
| --- | ---: | --- | --- |
| `10.0.1.0/24` | 65010 | L1 valid | allow at L1 |
| `10.0.2.0/24` | 65021 | L1 invalid | deny at L1 |
| `10.0.3.0/24` | 65099 | L1 invalid | deny at L1 |
| `10.0.4.0/24` | 65041 | L1 not-found, L2 invalid | set-localpref at L2 |
| `10.0.5.0/24` | 65050 | L1 not-found, L2 valid | allow at L2 |
| `10.0.6.0/24` | 65061 | L1 not-found, L2 not-found, L3 invalid | set-large-community at L3 |

## Model A Interpretation

The OpenBGPD native RTR/OVS path is used for Level 1.  Lower levels are
kept source-separated as generated origin-sets.  Import policy applies
the on-invalid action configured for the first level that determines an
Invalid result.  Higher-priority Valid or Invalid results stop lower
levels from silently changing the route.
