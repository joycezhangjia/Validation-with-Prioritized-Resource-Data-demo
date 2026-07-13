#!/usr/bin/env python3
"""Generate the Model B priority-aware merge demo.

This script stands in for the router-side validation-data import path.  It
imports multiple validation inputs, attaches locally configured priority, builds
one priority-aware validation view, and then compiles the decisive per-route
actions into ordinary OpenBGPD policy for the executable demo.
"""

import ipaddress
import json
import re
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def read_json(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def normalize_asn(value):
    if isinstance(value, int):
        return value
    match = re.fullmatch(r"AS(\d+)", str(value).strip(), re.IGNORECASE)
    if match:
        return int(match.group(1))
    return int(value)


def source_path(config_path, raw):
    path = Path(raw)
    if path.is_absolute():
        return path
    return (config_path.parent / path).resolve()


def action_label(action):
    kind = action["action"]
    if kind == "allow":
        return "allow"
    if kind == "deny":
        return "deny"
    if kind == "set-localpref":
        return f"set localpref {int(action['localpref'])}"
    if kind == "set-large-community":
        return f"set large-community {action['large_community']}"
    raise ValueError(f"unsupported action: {kind}")


def action_to_openbgpd(action):
    kind = action["action"]
    if kind == "deny":
        return "deny"
    if kind == "set-localpref":
        return f"set {{ localpref {int(action['localpref'])} }}"
    if kind == "set-large-community":
        return f"set {{ large-community {action['large_community']} }}"
    raise ValueError(f"unsupported action: {kind}")


def action_set_name(action):
    kind = action["action"]
    if kind == "deny":
        return "modelb-final-deny"
    if kind == "set-localpref":
        return f"modelb-final-localpref-{int(action['localpref'])}"
    if kind == "set-large-community":
        value = action["large_community"].replace(":", "-")
        return f"modelb-final-large-community-{value}"
    raise ValueError(f"unsupported action: {kind}")


def load_assertions(path, level):
    data = read_json(path)
    assertions = []
    for idx, item in enumerate(data.get("roas", []), start=1):
        prefix = ipaddress.ip_network(item["prefix"], strict=False)
        assertions.append(
            {
                "id": f"L{level['level']}-{idx}",
                "level": level["level"],
                "source": level["name"],
                "input": level["input"],
                "priority": level["priority"],
                "prefix": str(prefix),
                "prefix_obj": prefix,
                "max_length": int(item["maxLength"]),
                "asn": normalize_asn(item["asn"]),
            }
        )
    return assertions


def public_assertion(assertion):
    return {
        "id": assertion["id"],
        "level": assertion["level"],
        "source": assertion["source"],
        "input": assertion["input"],
        "priority": assertion["priority"],
        "prefix": assertion["prefix"],
        "max_length": assertion["max_length"],
        "asn": assertion["asn"],
    }


def route_matches_assertion(route_net, assertion):
    return (
        route_net.subnet_of(assertion["prefix_obj"])
        and route_net.prefixlen <= assertion["max_length"]
    )


def evaluate_route(route, assertions):
    route_net = ipaddress.ip_network(route["prefix"], strict=False)
    origin = int(route["origin_as"])
    matched = [a for a in assertions if route_matches_assertion(route_net, a)]
    if not matched:
        return "not-found", []
    if any(a["asn"] == origin for a in matched):
        return "valid", matched
    return "invalid", matched


def build_priority_view(config, levels, assertions_by_level, routes):
    view = []
    for route in routes:
        evidence = []
        decisive = None
        suppressed = []
        for level in levels:
            result, matched = evaluate_route(route, assertions_by_level[level["level"]])
            item = {
                "level": level["level"],
                "source": level["name"],
                "input": level["input"],
                "priority": level["priority"],
                "result": result,
                "matched_assertions": [public_assertion(a) for a in matched],
            }
            evidence.append(item)
            if decisive is None and result in ("valid", "invalid"):
                decisive = item
            elif decisive is not None and result in ("valid", "invalid"):
                suppressed.append(
                    {
                        **item,
                        "suppressed_by_level": decisive["level"],
                        "suppressed_by_source": decisive["source"],
                        "reason": "lower-priority evidence cannot override the decisive higher-priority result",
                    }
                )

        if decisive is None:
            final_state = "not-found"
            final_action = {"action": "allow"}
            decisive_level = None
            decisive_source = None
            decisive_priority = None
        elif decisive["result"] == "valid":
            final_state = "valid"
            final_action = {"action": "allow"}
            decisive_level = decisive["level"]
            decisive_source = decisive["source"]
            decisive_priority = decisive["priority"]
        else:
            final_state = "invalid"
            decisive_level = decisive["level"]
            decisive_source = decisive["source"]
            decisive_priority = decisive["priority"]
            final_action = next(
                level["on_invalid"] for level in levels if level["level"] == decisive_level
            )

        view.append(
            {
                "id": route["id"],
                "prefix": route["prefix"],
                "origin_as": int(route["origin_as"]),
                "description": route.get("description", ""),
                "final_state": final_state,
                "decisive_level": decisive_level,
                "decisive_source": decisive_source,
                "decisive_priority": decisive_priority,
                "final_action": final_action,
                "evidence": evidence,
                "suppressed_evidence": suppressed,
            }
        )
    return view


def object_merge_report(levels, assertions_by_level):
    selected = []
    suppressed = []
    higher = []
    for level in levels:
        for assertion in assertions_by_level[level["level"]]:
            blocker = None
            for existing in higher:
                if (
                    assertion["prefix_obj"] == existing["prefix_obj"]
                    and assertion["max_length"] == existing["max_length"]
                    and assertion["asn"] != existing["asn"]
                ):
                    blocker = existing
                    break
            if blocker is None:
                selected.append(public_assertion(assertion))
                higher.append(assertion)
            else:
                suppressed.append(
                    {
                        "assertion": public_assertion(assertion),
                        "suppressed_by": public_assertion(blocker),
                        "reason": "same prefix and maxLength but different origin AS at a higher priority",
                    }
                )
    return {"selected": selected, "suppressed": suppressed}


def group_invalid_routes(view):
    grouped = defaultdict(list)
    action_by_group = {}
    for row in view:
        if row["final_state"] != "invalid":
            continue
        name = action_set_name(row["final_action"])
        grouped[name].append(row)
        action_by_group[name] = row["final_action"]
    return grouped, action_by_group


def write_bgpd(config, view):
    router = config["router"]
    injector = config["injector"]
    grouped, action_by_group = group_invalid_routes(view)

    lines = [
        f"AS {router['asn']}",
        f"router-id {router['router_id']}",
        "fib-update no",
        f"listen on {router['listen']} port {router['bgp_port']}",
        f"socket \"{router['socket']}\"",
        "",
        "# Model B demo: priority-aware validation view compiled to policy.",
        "# A native router implementation would keep the priority/provenance",
        "# fields internally instead of pre-generating these action sets.",
        "",
    ]
    for name in sorted(grouped):
        lines.append(f"origin-set \"{name}\" {{")
        for row in grouped[name]:
            lines.append(f"\t{row['prefix']} source-as {row['origin_as']}")
        lines.extend(["}", ""])

    lines.extend(
        [
            "group \"injector\" {",
            f"\tremote-as {injector['asn']}",
            "\tneighbor 127.0.0.1 {",
            "\t\tdescr \"exabgp-priority-merge\"",
            "\t\tlocal-address 127.0.0.1",
            "\t\tmultihop 2",
            "\t\tpassive",
            "\t}",
            "}",
            "",
        ]
    )

    for name in sorted(grouped):
        action = action_by_group[name]
        if action["action"] == "deny":
            lines.append(f"deny quick from group \"injector\" origin-set \"{name}\"")
        else:
            lines.append(
                f"match from group \"injector\" origin-set \"{name}\" "
                f"{action_to_openbgpd(action)}"
            )
    lines.append("allow from group \"injector\"")
    lines.append("")

    rendered = "\n".join(lines)
    (ROOT / "generated" / "bgpd-priority-merge.conf").write_text(rendered, encoding="utf-8")
    (ROOT / "etc" / "bgpd-priority-merge.conf").write_text(rendered, encoding="utf-8")


def write_exabgp(config, routes):
    router = config["router"]
    injector = config["injector"]
    lines = [
        "neighbor 127.0.0.1 {",
        f"  router-id {injector['router_id']};",
        "  local-address 127.0.0.1;",
        f"  local-as {injector['asn']};",
        f"  peer-as {router['asn']};",
        f"  connect {router['bgp_port']};",
        "",
        "  family {",
        "    ipv4 unicast;",
        "  }",
        "",
        "  static {",
    ]
    for route in routes:
        lines.append(
            f"    route {route['prefix']} next-hop 127.0.0.1 "
            f"as-path [ {injector['asn']} {route['origin_as']} ];"
        )
    lines.extend(["  }", "}", ""])
    rendered = "\n".join(lines)
    (ROOT / "generated" / "exabgp-priority-merge.conf").write_text(rendered, encoding="utf-8")
    (ROOT / "exabgp" / "priority-merge-routes.conf").write_text(rendered, encoding="utf-8")


def write_summary(levels, view, object_report):
    lines = [
        "# Model B Priority-Aware Merge Summary",
        "",
        "## Configured Inputs",
        "",
        "| Level | Source | Priority | Input | on-invalid |",
        "| ---: | --- | ---: | --- | --- |",
    ]
    for level in levels:
        lines.append(
            f"| {level['level']} | {level['name']} | {level['priority']} | "
            f"{level['input']} | {action_label(level['on_invalid'])} |"
        )

    lines.extend(
        [
            "",
            "## Route-Level Priority View",
            "",
            "| Route | Origin AS | Evidence by level | Final state | Decisive source | Final action | Suppressed evidence |",
            "| --- | ---: | --- | --- | --- | --- | --- |",
        ]
    )
    for row in view:
        evidence = ", ".join(
            f"L{item['level']} {item['result']}" for item in row["evidence"]
        )
        suppressed = ", ".join(
            f"L{item['level']} {item['result']} by {item['source']}"
            for item in row["suppressed_evidence"]
        ) or "-"
        decisive = (
            f"L{row['decisive_level']} {row['decisive_source']}"
            if row["decisive_level"] is not None
            else "-"
        )
        lines.append(
            f"| `{row['prefix']}` | {row['origin_as']} | {evidence} | "
            f"{row['final_state']} | {decisive} | {action_label(row['final_action'])} | "
            f"{suppressed} |"
        )

    lines.extend(
        [
            "",
            "## Object-Level Merge Report",
            "",
            f"- Selected assertions: {len(object_report['selected'])}",
            f"- Suppressed conflicting assertions: {len(object_report['suppressed'])}",
            "",
        ]
    )
    for item in object_report["suppressed"]:
        assertion = item["assertion"]
        blocker = item["suppressed_by"]
        lines.append(
            f"- `{assertion['prefix']}` AS{assertion['asn']} from L{assertion['level']} "
            f"is suppressed by AS{blocker['asn']} from L{blocker['level']}: {item['reason']}."
        )

    lines.extend(
        [
            "",
            "## Model B Interpretation",
            "",
            "The demo keeps priority/provenance after merge.  The final validation",
            "entry records which source decided the route and which lower-priority",
            "evidence was suppressed.  The generated OpenBGPD policy is an executable",
            "stand-in for a native router implementation of this local validation view.",
            "",
        ]
    )
    (ROOT / "generated" / "route-decision-summary.md").write_text(
        "\n".join(lines), encoding="utf-8"
    )


def main():
    config_path = ROOT / "config" / "priority-policy.json"
    config = read_json(config_path)
    levels = sorted(config["levels"], key=lambda x: x["level"])
    routes = read_json(source_path(config_path, config["test_routes"]))["routes"]
    assertions_by_level = {
        level["level"]: load_assertions(source_path(config_path, level["source"]), level)
        for level in levels
    }

    (ROOT / "generated").mkdir(exist_ok=True)
    (ROOT / "etc").mkdir(exist_ok=True)
    (ROOT / "exabgp").mkdir(exist_ok=True)

    view = build_priority_view(config, levels, assertions_by_level, routes)
    object_report = object_merge_report(levels, assertions_by_level)
    (ROOT / "generated" / "priority-validation-view.json").write_text(
        json.dumps(view, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
    )
    (ROOT / "generated" / "object-merge-report.json").write_text(
        json.dumps(object_report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
    )
    write_bgpd(config, view)
    write_exabgp(config, routes)
    write_summary(levels, view, object_report)
    print(f"generated Model B priority-merge demo under {ROOT}")


if __name__ == "__main__":
    main()
