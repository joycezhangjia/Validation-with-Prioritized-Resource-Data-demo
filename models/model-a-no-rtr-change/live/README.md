# Live OpenBGPD Demo

This directory contains a runnable Model A demo using OpenBGPD and ExaBGP.

## What It Starts

- OpenBGPD AS 65000 on `127.0.0.1:1179`.
- ExaBGP AS 65001 as one synthetic BGP peer.
- Nine test routes covering the RPKI x supplemental validation matrix.

The demo uses OpenBGPD's existing `roa-set` for authoritative RPKI-style VRPs
and separated `origin-set` policy input for supplemental/local evidence.  It
does not change RTR payloads.

## Run

From `/home/zj/prioritized-validation/demo`:

```sh
models/model-a-no-rtr-change/live/scripts/start-bgpd.sh
models/model-a-no-rtr-change/live/scripts/start-exabgp.sh
sleep 5
models/model-a-no-rtr-change/live/scripts/collect-results.sh
```

Stop the demo:

```sh
models/model-a-no-rtr-change/live/scripts/stop-live-demo.sh
```

## Current Result

- `show summary`: ExaBGP is established and 9 prefixes are received.
- `show rib in`: all 9 input routes are visible.
- `show rib`: 6 routes are accepted into the main RIB.
- The 3 authoritative RPKI `ovs invalid` routes are rejected.
- `192.0.3.0/24` is `ovs not-found` and supplemental-invalid.  It is accepted
  with `localpref 50` and large community `65000:100:20`.
- `203.0.114.0/24` is `ovs valid` and supplemental-invalid.  It remains valid
  and is marked with large community `65000:100:30`.

## Non-root Lab Patch

The 67 server account does not have passwordless sudo, while OpenBGPD normally
expects root privileges for production operation.  For this lab only, the
source tree has a demo-only patch that allows non-root startup and skips
chroot/privilege-dropping when already non-root:

`models/model-a-no-rtr-change/code/model-a-live-nonroot.patch`

This patch is not part of the proposed validation mechanism.  It does not
change OVS, RTR, route validation, or policy semantics.
