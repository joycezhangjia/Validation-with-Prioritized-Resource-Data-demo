# AI System Instructions

**FUTURE AI ASSISTANTS AND COPILOT SESSIONS: READ THIS ENTIRE DOCUMENT BEFORE SUGGESTING ANY NEW C, YACC, OR CODE CHANGES.** This file captures the complete implementation history of "draft-zhang-sidrops-prioritized-route-validation-00" in OpenBGPD. It includes all design decisions, code modifications, and technical details agreed upon in previous sessions. Do not propose changes that conflict with this architecture—refer to the specific structs, functions, and logic outlined here. If extending the code, ensure compatibility with the existing `roa_priority` fields, `struct roa_result`, and Yacc grammar. Always verify against the current codebase state before editing files.

# Project Overview

This project implements "draft-zhang-sidrops-prioritized-route-validation-00" (https://datatracker.ietf.org/doc/draft-zhang-sidrops-prioritized-route-validation/) in OpenBGPD to enable multi-priority Route Origin Validation (ROV). The core innovation is supporting "Invalid-[level]" states for differentiated BGP policies, allowing routers to treat ROAs from different sources (e.g., authoritative RPKI vs. AI-inferred) with varying credibility.

- **Key Goal**: Instead of binary valid/invalid/notfound, ROV now returns prioritized invalid states (e.g., Invalid-1 for high-credibility invalidation, Invalid-2 for lower). This enables rules like `deny from any ovs invalid priority 1` (discard high-priority invalids) or `match from any ovs invalid priority 2 set localpref 50` (deprioritize lower-priority invalids).
- **Core Logic**: Priority is an 8-bit unsigned integer where **lower values indicate higher credibility** (e.g., Priority 1 > Priority 2). For invalid routes covered by multiple ROAs, the system selects the most credible (lowest) priority. Valid routes use the exact priority of the matching ROA. Notfound routes default to 255.
- **Architecture Overview**: 
  - RTR PDUs carry priority in repurposed padding.
  - Internal `struct roa` stores priority.
  - Validation returns `struct roa_result` with state and priority.
  - Parser supports `ovs invalid priority <X>` syntax.
  - Filter engine checks priority for invalid matches.

# Comprehensive Implementation History (Steps 1-3)

## Step 1: RTR PDU and ROA Struct Modifications

**Objective**: Extend RTR protocol to carry priority in IPv4/IPv6 Prefix PDUs by repurposing unused padding. Update internal `struct roa` to store priority without changing struct size.

**Design Decisions**:
- Repurposed `uint8_t zero` (padding) in `struct rtr_ipv4` and `struct rtr_ipv6` as `uint8_t priority`.
- Repurposed `uint8_t pad` in `struct roa` as `uint8_t priority`.
- Parsing extracts priority from PDUs and assigns to `roa->priority`.

**Code Modifications**:
- **File: `rtr_proto.c`**:
  ```c
  struct rtr_ipv4 {
      struct rtr_header hdr;
      uint8_t flags;
      uint8_t prefixlen;
      uint8_t maxlen;
      uint8_t priority;  /* per draft-zhang-sidrops-prioritized-route-validation: 8-bit priority tag for ROA credibility */
      uint32_t prefix;
      uint32_t asnum;
  } __packed;

  struct rtr_ipv6 {
      struct rtr_header hdr;
      uint8_t flags;
      uint8_t prefixlen;
      uint8_t maxlen;
      uint8_t priority;  /* per draft-zhang-sidrops-prioritized-route-validation: 8-bit priority tag for ROA credibility */
      uint32_t prefix[4];
      uint32_t asnum;
  } __packed;

In rtr_parse_ipv4_prefix(): Added roa->priority = ip4.priority;

In rtr_parse_ipv6_prefix(): Added roa->priority = ip6.priority;

File: bgpd.h:
struct roa {
    RB_ENTRY(roa) entry;
    uint8_t aid;
    uint8_t prefixlen;
    uint8_t maxlen;
    uint8_t priority;  /* per draft-zhang-sidrops-prioritized-route-validation: credibility level from RTR PDU */
    uint32_t asnum;
    time_t expires;
    union {
        struct in_addr inet;
        struct in6_addr inet6;
    } prefix;
};

Step 2: Priority-Aware ROA Validation Logic
Objective: Modify ROA lookup to return both validation state and priority, enabling "Invalid-[level]" differentiation.

Design Decisions:

Introduced struct roa_result { int state; uint8_t priority; }; to encapsulate results.
Updated trie_roa_check() to return struct roa_result, calculating priority as: min among invalidating ROAs (lowest = most credible), exact for valid, 255 for notfound.
Added helpers: get_min_priority() (scans ROA sets for min priority) and get_roa_priority() (gets priority from matching ROA set).
Updated callers to set roa_priority in struct prefix and struct filterstate.
Overlap Handling: For invalid, aggregates min priority across all covering ROAs; for valid, uses matching ROA's priority.

Code Modifications:

File: bgpd.h:
struct roa_result {
    int state;      /* ROA_VALID, ROA_INVALID, or ROA_NOTFOUND */
    uint8_t priority;   /* credibility level: lower = more credible; 255 = not applicable */
};

File: rde_trie.c:

Updated trie_roa_check() signature: struct roa_result trie_roa_check(struct trie_head *th, struct bgpd_addr *prefix, uint8_t plen, uint32_t as);
Logic in trie_roa_check_v4() and trie_roa_check_v6(): Tracks min priority for invalid, sets exact for valid, 255 for notfound.
Added helpers:

static uint8_t get_min_priority(const struct set_table *st) { /* iterates ROA sets for min priority */ }
static uint8_t get_roa_priority(struct roa_set *rs) { /* returns priority from RB_MIN roa */ }

File: rde.h:

Added uint8_t roa_priority; to struct prefix and struct filterstate.
Updated prefix_set_vstate(struct prefix *p, uint8_t roa_vstate, uint8_t aspa_vstate, uint8_t roa_priority);
Updated rde_filterstate_set_vstate(struct filterstate *state, uint8_t roa_vstate, uint8_t aspa_state, uint8_t roa_priority);
File: rde.c:

rde_roa_validity() now returns struct roa_result.
Callers updated: struct roa_result rr = rde_roa_validity(...); then set roa_priority in prefixes/filterstates.

Step 3: Configuration Parser and Filter Engine Integration
Objective: Enable bgpd.conf rules like ovs invalid priority 2 for priority-based filtering.

Design Decisions:

Extended struct filter_vs with priority and priority_set for optional matching.
Yacc grammar: Added PRIORITY token, opt_priority rule, updated OVS to OVS validity opt_priority.
Filter Logic: For ROA_INVALID, checks if route's roa_priority <= rule's priority (allowing lower-or-equal credibility matches).
Code Modifications:

File: bgpd.h:
struct filter_vs {
    uint8_t validity;
    uint8_t is_set;
    uint8_t priority;      /* per draft-zhang-sidrops-prioritized-route-validation: max priority level for matching (lower = more credible) */
    uint8_t priority_set;  /* 1 if priority is specified, 0 otherwise */
};

File: parse.y:

Added %token PRIORITY, %type <priority> opt_priority, union struct { int set; int val; } priority;.
Added opt_priority : /* empty */ { $$.set = 0; } | PRIORITY NUMBER { $$.set = 1; $$.val = $2; };
Updated OVS rule: | OVS validity opt_priority { fmopts.m.ovs.validity = $2; fmopts.m.ovs.priority = $3.val; fmopts.m.ovs.priority_set = $3.set; fmopts.m.ovs.is_set = 1; }
Added "priority", PRIORITY to keyword table.
File: rde_filter.c:

In filter_match(): Extended OVS check to include priority for ROA_INVALID: if (match->ovs.priority_set && state->roa_priority > match->ovs.priority) return (0);
Pending/Future Work
Step 4: [Placeholder] Implement any remaining features, such as logging, testing, or extensions (e.g., priority in MRT dumps or control plane output).
Step 5+: [Placeholder] Integration testing, documentation updates, and potential optimizations (e.g., caching priorities).