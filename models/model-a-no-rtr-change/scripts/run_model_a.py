#!/usr/bin/env python3
"""Run the Model A priority-safe validation demo.

Model A intentionally does not change RTR payloads.  Authoritative RPKI
validation is represented as the ordinary OVS result.  Supplemental data is
kept as a source-separated local input and mapped to local policy actions.
"""

from __future__ import annotations

import argparse
import csv
import ipaddress
import json
from collections import Counter
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable


VALID = "Valid"
INVALID = "Invalid"
NOTFOUND = "NotFound"


@dataclass(frozen=True)
class Assertion:
    prefix: ipaddress._BaseNetwork
    maxlen: int
    asn: int
    source: str
    priority: int


@dataclass(frozen=True)
class Route:
    case_id: str
    description: str
    prefix: ipaddress._BaseNetwork
    origin_as: int


def read_assertions(path: Path) -> list[Assertion]:
    rows: list[Assertion] = []
    with path.open(newline="") as f:
        for row in csv.DictReader(f):
            rows.append(
                Assertion(
                    prefix=ipaddress.ip_network(row["prefix"]),
                    maxlen=int(row["maxlen"]),
                    asn=int(row["asn"]),
                    source=row["source"],
                    priority=int(row["priority"]),
                )
            )
    return rows


def read_routes(path: Path) -> list[Route]:
    rows: list[Route] = []
    with path.open(newline="") as f:
        for row in csv.DictReader(f):
            rows.append(
                Route(
                    case_id=row["case_id"],
                    description=row["description"],
                    prefix=ipaddress.ip_network(row["prefix"]),
                    origin_as=int(row["origin_as"]),
                )
            )
    return rows


def covers(assertion: Assertion, route: Route) -> bool:
    return (
        assertion.prefix.version == route.prefix.version
        and route.prefix.subnet_of(assertion.prefix)
        and route.prefix.prefixlen <= assertion.maxlen
    )


def validate(route: Route, assertions: Iterable[Assertion]) -> tuple[str, list[Assertion]]:
    covering = [a for a in assertions if covers(a, route)]
    if not covering:
        return NOTFOUND, []

    matching = [a for a in covering if a.asn == route.origin_as]
    if matching:
        return VALID, matching
    return INVALID, covering


def decide_action(rpki: str, supplemental: str) -> tuple[str, str]:
    if rpki == INVALID:
        if supplemental == VALID:
            return "reject", "authoritative RPKI Invalid; lower-priority Valid blocked"
        return "reject", "authoritative RPKI Invalid"

    if rpki == VALID:
        if supplemental == INVALID:
            return "accept_log_conflict", "authoritative RPKI Valid; supplemental conflict logged"
        return "accept", "authoritative RPKI Valid"

    if supplemental == VALID:
        return "accept_monitor", "RPKI NotFound; supplemental Valid used for local monitoring"
    if supplemental == INVALID:
        return "deprefer_warn", "RPKI NotFound; lower-priority supplemental Invalid is not a drop signal"
    return "normal_policy", "no validation data matched"


def assertion_refs(assertions: Iterable[Assertion]) -> str:
    return ";".join(
        f"{a.source}:{a.prefix}:maxlen={a.maxlen}:AS{a.asn}:priority={a.priority}"
        for a in assertions
    )


def bgpd_origin_set(name: str, assertions: Iterable[Assertion]) -> str:
    lines = [f'origin-set "{name}" {{']
    for a in assertions:
        maxlen = f" maxlen {a.maxlen}" if a.maxlen != a.prefix.prefixlen else ""
        lines.append(f"\t{a.prefix}{maxlen} source-as {a.asn}")
    lines.append("}")
    return "\n".join(lines)


def generated_invalid_route_set(name: str, rows: list[dict[str, str]]) -> str:
    lines = [f'origin-set "{name}" {{']
    for row in rows:
        if row["supplemental_result"] == INVALID:
            lines.append(f"\t{row['route_prefix']} source-as {row['origin_as']}")
    lines.append("}")
    return "\n".join(lines)


def write_csv(path: Path, rows: list[dict[str, str]]) -> None:
    if not rows:
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        writer.writeheader()
        writer.writerows(rows)


def write_summary(path: Path, rows: list[dict[str, str]], counters: Counter[str]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w") as f:
        f.write("# Model A Demo Results\n\n")
        f.write("Model A keeps RTR payloads unchanged. Authoritative RPKI data produces the ordinary OVS result, while supplemental data is evaluated as a separated local input and mapped to local policy. The experiment does not claim that current OpenBGPD exposes multiple independent OVS results; instead it demonstrates source-separated policy using ordinary OVS plus supplemental local input.\n\n")
        f.write("## Counters\n\n")
        for key in sorted(counters):
            f.write(f"- `{key}`: {counters[key]}\n")
        f.write("\n## Conflict Matrix\n\n")
        f.write("| Case | RPKI | Supplemental | Action | Reason |\n")
        f.write("| --- | --- | --- | --- | --- |\n")
        for row in rows:
            f.write(
                f"| `{row['case_id']}` | {row['rpki_result']} | {row['supplemental_result']} | "
                f"`{row['action']}` | {row['reason']} |\n"
            )


def write_openbgpd_snippet(path: Path, supplemental: list[Assertion], rows: list[dict[str, str]]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    text = f"""# Model A OpenBGPD policy snippet
#
# This snippet is generated by scripts/run_model_a.py.
# It does not change RTR payloads. Authoritative RPKI data should still be
# loaded through the ordinary roa-set/RTR path and matched with `ovs`.
# Supplemental data is represented as separate origin-sets used by local policy.
# Do not load lower-priority supplemental assertions into the same roa-set if
# the goal is to preserve source/priority context.

{bgpd_origin_set("supplemental-valid-origins", supplemental)}

{generated_invalid_route_set("supplemental-invalid-routes", rows)}

# Priority-safe local policy sketch:
#
# 1. Authoritative RPKI Invalid remains the strongest signal.
deny quick from ebgp ovs invalid

# 2. RPKI NotFound + supplemental Valid may be accepted and marked for audit.
match from ebgp ovs not-found origin-set "supplemental-valid-origins" set {{
\tlarge-community local-as:100:10
}}

# 3. RPKI NotFound + supplemental Invalid is only deprecated/warned, not dropped.
match from ebgp ovs not-found origin-set "supplemental-invalid-routes" set {{
\tlocalpref -50
\tlarge-community local-as:100:20
}}

# 4. RPKI Valid + supplemental Invalid is accepted, but marked as a conflict.
match from ebgp ovs valid origin-set "supplemental-invalid-routes" set {{
\tlarge-community local-as:100:30
}}
"""
    path.write_text(text)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--routes", type=Path, required=True)
    parser.add_argument("--rpki", type=Path, required=True)
    parser.add_argument("--supplemental", type=Path, required=True)
    parser.add_argument("--outdir", type=Path, required=True)
    args = parser.parse_args()

    routes = read_routes(args.routes)
    rpki = read_assertions(args.rpki)
    supplemental = read_assertions(args.supplemental)

    rows: list[dict[str, str]] = []
    counters: Counter[str] = Counter()

    for route in routes:
        rpki_result, rpki_matches = validate(route, rpki)
        supp_result, supp_matches = validate(route, supplemental)
        action, reason = decide_action(rpki_result, supp_result)

        counters["total_routes"] += 1
        counters[f"rpki_{rpki_result.lower()}"] += 1
        counters[f"supplemental_{supp_result.lower()}"] += 1
        counters[f"action_{action}"] += 1
        if rpki_result in {VALID, INVALID} and supp_result in {VALID, INVALID} and rpki_result != supp_result:
            counters["conflicts_detected"] += 1
        if rpki_result == INVALID and supp_result == VALID:
            counters["lower_priority_override_blocked"] += 1

        rows.append(
            {
                "case_id": route.case_id,
                "description": route.description,
                "route_prefix": str(route.prefix),
                "origin_as": str(route.origin_as),
                "rpki_result": rpki_result,
                "supplemental_result": supp_result,
                "action": action,
                "reason": reason,
                "rpki_evidence": assertion_refs(rpki_matches),
                "supplemental_evidence": assertion_refs(supp_matches),
            }
        )

    args.outdir.mkdir(parents=True, exist_ok=True)
    write_csv(args.outdir / "model_a_results.csv", rows)
    (args.outdir / "model_a_results.json").write_text(json.dumps(rows, indent=2))
    write_summary(args.outdir / "model_a_summary.md", rows, counters)
    write_openbgpd_snippet(args.outdir / "generated-openbgpd-policy.conf", supplemental, rows)

    print(f"Wrote {len(rows)} route results to {args.outdir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
