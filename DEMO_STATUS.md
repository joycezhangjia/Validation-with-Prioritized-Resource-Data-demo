# Demo Workspace Status

This directory is currently based on `openbgpd-portable/openbgpd-portable`.

## Current State

- Remote: `origin https://github.com/openbgpd-portable/openbgpd-portable.git`
- Branch: `master`, aligned with `origin/master` at inspection time.
- Tracked source changes: none detected by `git diff`.
- Ignored OpenBGPD source files under `src/` were also inspected directly, because this portable repository ignores copied upstream source files.
- Untracked file: `copilot-context.md`.
- Many OpenBGPD generated/imported files are ignored by `.gitignore`, including copied OpenBSD source files, generated `configure` files, and local `bgpd.conf`.

## What Was Found

The file `copilot-context.md` records an older implementation plan for `draft-zhang-sidrops-prioritized-route-validation-00`. That plan describes carrying priority in RTR PDU padding and adding syntax such as `ovs invalid priority <N>`.

However, the current checked source does not contain the described implementation artifacts, such as:

- `roa_priority`
- `struct roa_result`
- `priority_set`
- `ovs invalid priority`
- priority-aware RTR prefix parsing

The current RTR prefix PDU structs still use the ordinary padding/zero fields:

- `struct rtr_ipv4` contains `uint8_t zero`
- `struct rtr_ipv6` contains `uint8_t zero`
- `struct roa` contains `uint8_t pad`

No assignment such as `roa->priority = ip4.priority` or equivalent was found.

Therefore, the current code should be treated as an upstream OpenBGPD baseline plus a historical design note, not as a completed prioritized-validation implementation.

## Reuse Decision

Reusable:

- OpenBGPD portable source tree and build environment.
- Imported OpenBSD source snapshot under ignored files.
- Example `bgpd.conf` as a starting point for policy experiments.
- `copilot-context.md` as historical context for Model C-style protocol-extension thinking.

Not directly reusable as current implementation:

- The older RTR-padding priority design described in `copilot-context.md`, because it is not present in the current source and is too protocol-extension-first for the current draft positioning.

Rollback decision:

- No destructive rollback was performed. The tracked repository is already clean.
- The untracked `copilot-context.md` was preserved because it may be useful as historical design context.

## Git Upload Status

At inspection time, this workspace itself is not connected to the Jia-owned demo repository. It is a clone of the official OpenBGPD portable repository, with only the official `origin` remote configured and no local commits ahead of `origin/master`.

The GitHub repository `joycezhangjia/Validation-with-Prioritized-Resource-Data-demo` exists, but currently only contains the initial `README.md` commit. The OpenBGPD demo workspace has not yet been pushed there.
