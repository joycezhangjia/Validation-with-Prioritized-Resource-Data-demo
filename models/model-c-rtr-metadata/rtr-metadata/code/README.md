# Model C Code Changes

Model C builds on the native OpenBGPD Model B prototype.

Additional Model C change:

- `src/bgpd/rtr_proto.c` treats the reserved `zero` byte in IPv4/IPv6 Prefix
  PDUs as a per-VRP priority metadata byte when the value is non-zero.
- If the byte is zero, the router falls back to the local RTR session priority,
  preserving Model B behavior for ordinary RTR payloads.

The complete modified `rtr_proto.c` used by this PoC is stored under
`modified-openbgpd-files/`.
