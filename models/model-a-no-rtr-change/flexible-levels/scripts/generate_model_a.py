#!/usr/bin/env python3
"""Generate an OpenBGPD Model A demo from a priority policy config.

The generator keeps OpenBGPD's native RTR/OVS path for level 1 and turns lower
priority sources into source-specific origin-sets.  The origin-sets are
computed against the configured test routes so the demo can show which level
actually determines each route's final action.
"""

import ipaddress
import json
import re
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


def load_assertions(path):
    data = read_json(path)
    assertions = []
    for item in data.get("roas", []):
        assertions.append(
            {
                "prefix": ipaddress.ip_network(item["prefix"], strict=False),
                "max_length": int(item["maxLength"]),
                "asn": normalize_asn(item["asn"]),
            }
        )
    return assertions


def route_result(route, assertions):
    route_net = ipaddress.ip_network(route["prefix"], strict=False)
    origin = int(route["origin_as"])
    covering = [
        a for a in assertions
        if route_net.subnet_of(a["prefix"]) and route_net.prefixlen <= a["max_length"]
    ]
    if not covering:
        return "not-found"
    if any(a["asn"] == origin for a in covering):
        return "valid"
    return "invalid"


def action_to_openbgpd(action):
    kind = action["action"]
    if kind == "deny":
        return "deny"
    if kind == "set-localpref":
        return f"set {{ localpref {int(action['localpref'])} }}"
    if kind == "set-large-community":
        return f"set {{ large-community {action['large_community']} }}"
    raise ValueError(f"unsupported on_invalid action: {kind}")


def build_oracle(levels, assertions_by_level, routes):
    rows = []
    lower_invalid_sets = {level["level"]: [] for level in levels if level["level"] > 1}
    for route in routes:
        row = {
            "id": route["id"],
            "prefix": route["prefix"],
            "origin_as": route["origin_as"],
            "description": route.get("description", ""),
            "results": [],
            "final_level": None,
            "final_result": "not-found",
            "final_action": "allow",
        }
        decided = False
        for level in levels:
            level_no = level["level"]
            result = route_result(route, assertions_by_level[level_no])
            row["results"].append(
                {
                    "level": level_no,
                    "name": level["name"],
                    "result": result,
                }
            )
            if result == "invalid":
                row["final_level"] = level_no
                row["final_result"] = "invalid"
                row["final_action"] = level["on_invalid"]["action"]
                if level_no > 1:
                    lower_invalid_sets[level_no].append(route)
                decided = True
                break
            if result == "valid":
                row["final_level"] = level_no
                row["final_result"] = "valid"
                row["final_action"] = "allow"
                decided = True
                break
        if not decided:
            row["final_action"] = "allow"
        rows.append(row)
    return rows, lower_invalid_sets


def write_bgpd(config, levels, lower_invalid_sets):
    router = config["router"]
    injector = config["injector"]
    lines = [
        f"AS {router['asn']}",
        f"router-id {router['router_id']}",
        "fib-update no",
        f"listen on {router['listen']} port {router['bgp_port']}",
        f"socket \"{router['socket']}\"",
        "",
    ]
    for level in levels:
        if level["input"] == "rtr":
            rtr = level["rtr"]
            lines.extend([
                f"rtr {rtr['host']} {{",
                f"\tdescr \"level{level['level']}-{level['name']}\"",
                f"\tport {rtr['port']}",
                "}",
                "",
            ])

    for level in levels:
        if level["level"] <= 1:
            continue
        set_name = f"level{level['level']}-{level['name']}-invalid"
        lines.append(f"origin-set \"{set_name}\" {{")
        for route in lower_invalid_sets[level["level"]]:
            lines.append(f"\t{route['prefix']} source-as {route['origin_as']}")
        lines.extend(["}", ""])

    lines.extend([
        "group \"injector\" {",
        f"\tremote-as {injector['asn']}",
        "\tneighbor 127.0.0.1 {",
        "\t\tdescr \"exabgp-flexible-levels\"",
        "\t\tlocal-address 127.0.0.1",
        "\t\tmultihop 2",
        "\t\tpassive",
        "\t}",
        "}",
        "",
    ])

    l1 = levels[0]
    if l1["on_invalid"]["action"] == "deny":
        lines.append("deny quick from group \"injector\" ovs invalid")
    else:
        lines.append(
            f"match from group \"injector\" ovs invalid "
            f"{action_to_openbgpd(l1['on_invalid'])}"
        )

    for level in levels[1:]:
        set_name = f"level{level['level']}-{level['name']}-invalid"
        action = action_to_openbgpd(level["on_invalid"])
        lines.append(
            f"match from group \"injector\" ovs not-found "
            f"origin-set \"{set_name}\" {action}"
        )
    lines.append("allow from group \"injector\"")
    lines.append("")

    out = ROOT / "generated" / "bgpd-flexible-levels.conf"
    out.write_text("\n".join(lines), encoding="utf-8")
    (ROOT / "etc" / "bgpd-flexible-levels.conf").write_text("\n".join(lines), encoding="utf-8")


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
    out = ROOT / "generated" / "exabgp-flexible-levels.conf"
    out.write_text("\n".join(lines), encoding="utf-8")
    (ROOT / "exabgp" / "flexible-levels-routes.conf").write_text("\n".join(lines), encoding="utf-8")


def write_summary(levels, oracle):
    lines = [
        "# Model A Flexible Levels Summary",
        "",
        "## Configured Levels",
        "",
        "| Level | Source | Input | on-invalid |",
        "| ---: | --- | --- | --- |",
    ]
    for level in levels:
        lines.append(
            f"| {level['level']} | {level['name']} | {level['input']} | "
            f"`{json.dumps(level['on_invalid'], ensure_ascii=False)}` |"
        )
    lines.extend([
        "",
        "## Expected Route Outcomes",
        "",
        "| Route | Origin AS | Level results | Final action |",
        "| --- | ---: | --- | --- |",
    ])
    for row in oracle:
        results = ", ".join(f"L{x['level']} {x['result']}" for x in row["results"])
        lines.append(
            f"| `{row['prefix']}` | {row['origin_as']} | {results} | "
            f"{row['final_action']} at L{row['final_level'] or '-'} |"
        )
    lines.extend([
        "",
        "## Model A Interpretation",
        "",
        "The OpenBGPD native RTR/OVS path is used for Level 1.  Lower levels are",
        "kept source-separated as generated origin-sets.  Import policy applies",
        "the on-invalid action configured for the first level that determines an",
        "Invalid result.  Higher-priority Valid or Invalid results stop lower",
        "levels from silently changing the route.",
        "",
    ])
    (ROOT / "generated" / "oracle-summary.md").write_text("\n".join(lines), encoding="utf-8")


def main():
    config_path = ROOT / "config" / "priority-policy.json"
    config = read_json(config_path)
    levels = sorted(config["levels"], key=lambda x: x["level"])
    assertions_by_level = {
        level["level"]: load_assertions(source_path(config_path, level["source"]))
        for level in levels
    }
    routes = read_json(source_path(config_path, config["test_routes"]))["routes"]
    oracle, lower_invalid_sets = build_oracle(levels, assertions_by_level, routes)
    (ROOT / "generated").mkdir(exist_ok=True)
    (ROOT / "etc").mkdir(exist_ok=True)
    (ROOT / "exabgp").mkdir(exist_ok=True)
    write_bgpd(config, levels, lower_invalid_sets)
    write_exabgp(config, routes)
    (ROOT / "generated" / "oracle.json").write_text(
        json.dumps(oracle, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )
    write_summary(levels, oracle)
    print(f"generated Model A flexible demo under {ROOT}")


if __name__ == "__main__":
    main()
