# Modified OpenBGPD Files for Model B

The demo repository does not track the full OpenBGPD source tree under `src/`.
For review and reuse, this directory contains the OpenBGPD files modified for
the native Model B prototype.

Copy `modified-openbgpd-files/src/...` over an OpenBGPD source tree with the
same layout, then build normally.

## Main Changes

- `rtr { priority N }` local session configuration.
- RTR-imported ROA/VRP records carry the local session priority without changing
  RTR payloads.
- ROA validation returns `(state, priority)` instead of only `state`.
- The validation algorithm selects the highest-priority covering evidence first;
  lower-priority Valid evidence cannot override a higher-priority Invalid result.
- Routes store the decisive ROA priority in RIB/filter state.
- Filter syntax supports `ovs invalid priority N`.
- `bgpctl show rtr` displays session priority.
- `bgpctl show rib detail` displays the decisive OVS priority.
