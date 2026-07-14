# Live OpenBGPD Regression

Run date: 2026-07-14.

The original six-route correctness test was rerun for Models A, B, and C after
the full-ROA benchmark. All RTR sessions were established before route
injection.

## Common Observed Result

- Six routes were received from ExaBGP.
- Four routes remained in the Loc-RIB.
- `10.0.2.0/24` and `10.0.3.0/24` were denied by decisive L1 Invalid evidence.
- `10.0.4.0/24` was accepted with `localpref 50` after an L2 Invalid result.
- `10.0.6.0/24` was accepted with large community `65001:100:3` after an L3
  Invalid result.
- Higher-priority Valid or Invalid evidence was not silently overridden by a
  lower-priority source.

## Architecture Evidence

- Model A: one established ordinary RTR session plus two source-separated
  `origin-set` policy inputs. Native L1 OVS denied the two L1-Invalid routes.
- Model B: three established ordinary RTR sessions with local priorities 100,
  50, and 10. `bgpctl show rib detail` displayed the decisive priority.
- Model C: one established metadata-capable RTR session carrying mixed
  per-object priorities. The resulting route states and actions matched Model B.

Captured `bgpctl` outputs are stored in the `model-a`, `model-b`, and `model-c`
subdirectories. The startup sequence deliberately waits for each mock RTR
listener before starting OpenBGPD; otherwise OpenBGPD's normal retry timer can
leave a short demo run in NotFound state.
