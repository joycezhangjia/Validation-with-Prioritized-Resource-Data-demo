#!/usr/bin/env python3
"""Benchmark ROA-only ROV and prioritized validation Models A, B, and C."""

from __future__ import annotations

import argparse
import csv
import ipaddress
import json
import os
import re
import statistics
import struct
import subprocess
import sys
import time
from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DEMO_ROOT = ROOT.parents[1]
RAW = ROOT / "raw"
GENERATED = ROOT / "generated"
RESULTS = ROOT / "results"

FLAG_ANNOUNCE = 1
IPV4_PREFIX = 4
IPV6_PREFIX = 6
MODELS = ("R", "A", "B", "C")
PRIORITIES = (100, 50, 10)


def write_text(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def read_vrps(path: Path) -> list[tuple[str, int, int]]:
    rows = []
    with path.open(encoding="utf-8") as handle:
        for line in handle:
            if not line.strip():
                continue
            prefix, maxlen, asn = line.rstrip("\n").split("\t")
            rows.append((prefix, int(maxlen), int(asn)))
    return rows


def read_routes(path: Path) -> list[tuple[str, int]]:
    rows = []
    with path.open(encoding="utf-8") as handle:
        for line in handle:
            if not line.strip():
                continue
            prefix, asn = line.rstrip("\n").split("\t")
            rows.append((prefix, int(asn)))
    return rows


def base_config(socket_path: Path, listen_port: int, router_id: str) -> str:
    return f"""AS 65000
router-id {router_id}
fib-update no
listen on 127.0.0.1 port {listen_port}
socket "{socket_path}"

"""


def injector_config() -> str:
    return """group "injector" {
	remote-as 65001
	neighbor 127.0.0.1 {
		descr "full-roa-scale-injector"
		local-address 127.0.0.1
		multihop 2
		passive
	}
}

"""


def origin_set(name: str, vrps: list[tuple[str, int, int]]) -> str:
    lines = [f'origin-set "{name}" {{\n']
    seen = set()
    for prefix, _maxlen, asn in vrps:
        row = (prefix, asn)
        if row in seen:
            continue
        seen.add(row)
        lines.append(f"\t{prefix} source-as {asn}\n")
    lines.append("}\n\n")
    return "".join(lines)


def generate_configs() -> dict:
    GENERATED.mkdir(parents=True, exist_ok=True)
    l2 = read_vrps(RAW / "operator-supplemental.tsv")
    l3 = read_vrps(RAW / "irr.tsv")

    r = [base_config(GENERATED / "model-r.sock", 1380, "192.0.2.80")]
    r.append('rtr 127.0.0.1 {\n\tdescr "full-rpki-roa"\n\tport 9380\n}\n\n')
    r.append(injector_config())
    r.append('deny quick from group "injector" ovs invalid\nallow from group "injector"\n')
    write_text(GENERATED / "model-r.conf", "".join(r))

    a = [base_config(GENERATED / "model-a.sock", 1381, "192.0.2.81")]
    a.append('rtr 127.0.0.1 {\n\tdescr "level1-rpki"\n\tport 9381\n}\n\n')
    a.append(origin_set("level2-operator-supplemental", l2))
    a.append(origin_set("level3-irr-derived", l3))
    a.append(injector_config())
    a.append(
        """deny quick from group "injector" ovs invalid
match from group "injector" ovs not-found origin-set "level2-operator-supplemental" set { localpref 50 }
match from group "injector" ovs not-found origin-set "level3-irr-derived" set { large-community 65001:100:3 }
allow from group "injector"
"""
    )
    write_text(GENERATED / "model-a.conf", "".join(a))

    b = [base_config(GENERATED / "model-b.sock", 1382, "192.0.2.82")]
    for description, port, priority in (
        ("level1-rpki", 9382, 100),
        ("level2-operator-supplemental", 9383, 50),
        ("level3-irr-derived", 9384, 10),
    ):
        b.append(
            f'rtr 127.0.0.1 {{\n\tdescr "{description}"\n\tport {port}\n\tpriority {priority}\n}}\n\n'
        )
    b.append(injector_config())
    b.append(
        """deny quick from group "injector" ovs invalid priority 100
match from group "injector" ovs invalid priority 50 set { localpref 50 }
match from group "injector" ovs invalid priority 10 set { large-community 65001:100:3 }
allow from group "injector"
"""
    )
    write_text(GENERATED / "model-b.conf", "".join(b))

    c = [base_config(GENERATED / "model-c.sock", 1383, "192.0.2.83")]
    c.append('rtr 127.0.0.1 {\n\tdescr "metadata-priority-cache"\n\tport 9385\n}\n\n')
    c.append(injector_config())
    c.append(
        """deny quick from group "injector" ovs invalid priority 100
match from group "injector" ovs invalid priority 50 set { localpref 50 }
match from group "injector" ovs invalid priority 10 set { large-community 65001:100:3 }
allow from group "injector"
"""
    )
    write_text(GENERATED / "model-c.conf", "".join(c))

    raw_manifest = json.loads((RAW / "manifest.json").read_text(encoding="utf-8"))
    manifest = {
        "date": raw_manifest["date"],
        "route_records": raw_manifest["routes"]["selected_unique_records"],
        "roa_records": raw_manifest["roa"]["selected_unique_records"],
        "operator_supplemental_records": raw_manifest["operator_supplemental"]["selected_unique_records"],
        "irr_records": raw_manifest["irr"]["selected_unique_records"],
        "config_bytes": {
            model: (GENERATED / f"model-{model.lower()}.conf").stat().st_size for model in MODELS
        },
    }
    write_text(GENERATED / "manifest.json", json.dumps(manifest, indent=2) + "\n")
    return manifest


def pdu_header(version: int, pdu_type: int, session_id: int, length: int) -> bytes:
    return struct.pack("!BBHI", version, pdu_type, session_id, length)


def prefix_pdu(prefix: str, max_length: int, asn: int, priority: int = 0) -> bytes:
    net = ipaddress.ip_network(prefix, strict=False)
    if net.version == 4:
        return (
            pdu_header(1, IPV4_PREFIX, 0, 20)
            + struct.pack(
                "!BBBBII",
                FLAG_ANNOUNCE,
                net.prefixlen,
                int(max_length),
                int(priority),
                int(net.network_address),
                int(asn),
            )
        )
    return (
        pdu_header(1, IPV6_PREFIX, 0, 32)
        + struct.pack("!BBBB", FLAG_ANNOUNCE, net.prefixlen, int(max_length), int(priority))
        + net.network_address.packed
        + struct.pack("!I", int(asn))
    )


def write_payload(path: Path, groups: list[tuple[list[tuple[str, int, int]], int]]) -> dict:
    records = 0
    ipv4 = 0
    ipv6 = 0
    start = time.perf_counter()
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as handle:
        for rows, priority in groups:
            for prefix, maxlen, asn in rows:
                handle.write(prefix_pdu(prefix, maxlen, asn, priority))
                records += 1
                if ":" in prefix:
                    ipv6 += 1
                else:
                    ipv4 += 1
    return {
        "path": str(path.relative_to(ROOT)),
        "records": records,
        "ipv4": ipv4,
        "ipv6": ipv6,
        "bytes": path.stat().st_size,
        "elapsed_sec": time.perf_counter() - start,
    }


def build_rtr_payloads() -> dict:
    start = time.perf_counter()
    l1 = read_vrps(RAW / "roa-full.tsv")
    l2 = read_vrps(RAW / "operator-supplemental.tsv")
    l3 = read_vrps(RAW / "irr.tsv")
    payload_dir = GENERATED / "rtr-payloads"

    roa = write_payload(payload_dir / "roa-standard.bin", [(l1, 0)])
    b_l2 = write_payload(payload_dir / "model-b-level2-standard.bin", [(l2, 0)])
    b_l3 = write_payload(payload_dir / "model-b-level3-standard.bin", [(l3, 0)])
    c = write_payload(payload_dir / "model-c-priority-metadata.bin", [(l1, 100), (l2, 50), (l3, 10)])
    result = {
        "build_elapsed_sec": time.perf_counter() - start,
        "files": {"roa_standard": roa, "model_b_l2": b_l2, "model_b_l3": b_l3, "model_c": c},
        "model_payload_bytes": {
            "R": roa["bytes"],
            "A": roa["bytes"],
            "B": roa["bytes"] + b_l2["bytes"] + b_l3["bytes"],
            "C": c["bytes"],
        },
        "model_rtr_sessions": {"R": 1, "A": 1, "B": 3, "C": 1},
    }
    write_text(RESULTS / "rtr_payloads.json", json.dumps(result, indent=2) + "\n")
    return result


def parse_time_output(stderr: str) -> tuple[float | None, int | None]:
    elapsed = None
    rss = None
    for line in stderr.splitlines():
        if "Elapsed (wall clock) time" in line:
            value = line.split(": ", 1)[-1].strip()
            parts = value.split(":")
            try:
                if len(parts) == 3:
                    elapsed = int(parts[0]) * 3600 + int(parts[1]) * 60 + float(parts[2])
                elif len(parts) == 2:
                    elapsed = int(parts[0]) * 60 + float(parts[1])
                else:
                    elapsed = float(parts[0])
            except ValueError:
                pass
        elif "Maximum resident set size" in line:
            match = re.search(r"(\d+)", line)
            if match:
                rss = int(match.group(1))
    return elapsed, rss


def run_config_parse(model: str, repetition: int, timeout: int = 600) -> dict:
    conf = GENERATED / f"model-{model.lower()}.conf"
    command = [
        "/usr/bin/time",
        "-v",
        str(DEMO_ROOT / "src/bgpd/bgpd"),
        "-n",
        "-f",
        str(conf),
    ]
    start = time.perf_counter()
    proc = subprocess.run(
        command,
        cwd=DEMO_ROOT,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=timeout,
        env={**os.environ, "BGPD_DEMO_NO_ROOT": "1"},
    )
    parent_elapsed = time.perf_counter() - start
    elapsed, rss = parse_time_output(proc.stderr)
    return {
        "model": model,
        "repetition": repetition,
        "ok": proc.returncode == 0,
        "returncode": proc.returncode,
        "elapsed_sec": parent_elapsed,
        "time_command_elapsed_sec": elapsed,
        "rss_kb": rss,
        "stderr_tail": "\n".join(proc.stderr.splitlines()[-8:]),
    }


def new_index():
    return {
        4: defaultdict(lambda: defaultdict(list)),
        6: defaultdict(lambda: defaultdict(list)),
    }


def build_standard_index(rows: list[tuple[str, int, int]]):
    index = new_index()
    for prefix, maxlen, asn in rows:
        net = ipaddress.ip_network(prefix, strict=False)
        index[net.version][net.prefixlen][int(net.network_address)].append((maxlen, asn))
    return index


def build_priority_index(groups: list[tuple[int, list[tuple[str, int, int]]]]):
    index = new_index()
    for priority, rows in groups:
        for prefix, maxlen, asn in rows:
            net = ipaddress.ip_network(prefix, strict=False)
            index[net.version][net.prefixlen][int(net.network_address)].append((maxlen, asn, priority))
    return index


MASKS = {
    bits: {
        plen: (((1 << bits) - 1) << (bits - plen)) & ((1 << bits) - 1) if plen else 0
        for plen in range(bits + 1)
    }
    for bits in (32, 128)
}


def validate_standard(index, route, origin: int) -> str:
    bits = 32 if route.version == 4 else 128
    route_int = int(route.network_address)
    covering = False
    valid = False
    family = index[route.version]
    masks = MASKS[bits]
    for plen in range(route.prefixlen + 1):
        records = family.get(plen, {}).get(route_int & masks[plen])
        if not records:
            continue
        for maxlen, asn in records:
            if route.prefixlen <= maxlen:
                covering = True
                if asn == origin:
                    valid = True
    if valid:
        return "valid"
    if covering:
        return "invalid"
    return "not-found"


def validate_priority(index, route, origin: int) -> tuple[str, int]:
    bits = 32 if route.version == 4 else 128
    route_int = int(route.network_address)
    states: dict[int, list[bool]] = {}
    family = index[route.version]
    masks = MASKS[bits]
    for plen in range(route.prefixlen + 1):
        records = family.get(plen, {}).get(route_int & masks[plen])
        if not records:
            continue
        for maxlen, asn, priority in records:
            if route.prefixlen > maxlen:
                continue
            state = states.setdefault(priority, [False, False])
            state[0] = True
            if asn == origin:
                state[1] = True
    if not states:
        return "not-found", 0
    priority = max(states)
    return ("valid" if states[priority][1] else "invalid"), priority


def action_for(state: str, priority: int) -> str:
    if state != "invalid":
        return "accept"
    return {100: "deny", 50: "deprefer", 10: "tag"}.get(priority, "accept")


def simulate_worker(model: str) -> dict:
    total_start = time.perf_counter()
    load_start = time.perf_counter()
    routes = read_routes(RAW / "bgp_routes.tsv")
    l1 = read_vrps(RAW / "roa-full.tsv")
    l2 = read_vrps(RAW / "operator-supplemental.tsv") if model != "R" else []
    l3 = read_vrps(RAW / "irr.tsv") if model != "R" else []
    parsed_routes = [(ipaddress.ip_network(prefix, strict=False), origin) for prefix, origin in routes]
    load_sec = time.perf_counter() - load_start

    index_start = time.perf_counter()
    if model == "R":
        index = build_standard_index(l1)
        indexes = None
    elif model == "A":
        indexes = [(100, build_standard_index(l1)), (50, build_standard_index(l2)), (10, build_standard_index(l3))]
        index = None
    elif model in {"B", "C"}:
        index = build_priority_index([(100, l1), (50, l2), (10, l3)])
        indexes = None
    else:
        raise ValueError(model)
    index_sec = time.perf_counter() - index_start

    state_counts = {"valid": 0, "invalid": 0, "not-found": 0}
    action_counts = {"deny": 0, "deprefer": 0, "tag": 0, "accept": 0}
    priority_counts = {100: 0, 50: 0, 10: 0, 0: 0}
    lookup_start = time.perf_counter()
    for route, origin in parsed_routes:
        if model == "R":
            state = validate_standard(index, route, origin)
            priority = 100 if state != "not-found" else 0
        elif model == "A":
            state = "not-found"
            priority = 0
            for candidate_priority, candidate_index in indexes:
                candidate_state = validate_standard(candidate_index, route, origin)
                if candidate_state != "not-found":
                    state = candidate_state
                    priority = candidate_priority
                    break
        else:
            state, priority = validate_priority(index, route, origin)
        state_counts[state] += 1
        priority_counts[priority] += 1
        action_counts[action_for(state, priority)] += 1
    lookup_sec = time.perf_counter() - lookup_start

    return {
        "model": model,
        "routes": len(routes),
        "l1_vrps": len(l1),
        "l2_vrps": len(l2),
        "l3_vrps": len(l3),
        "load_sec": load_sec,
        "index_sec": index_sec,
        "lookup_sec": lookup_sec,
        "internal_total_sec": time.perf_counter() - total_start,
        **{f"state_{name}": value for name, value in state_counts.items()},
        **{f"action_{name}": value for name, value in action_counts.items()},
        **{f"decision_priority_{priority}": value for priority, value in priority_counts.items()},
    }


def run_simulation(model: str, repetition: int, timeout: int = 1800) -> dict:
    command = [
        "/usr/bin/time",
        "-v",
        sys.executable,
        str(Path(__file__).resolve()),
        "simulate-worker",
        "--model",
        model,
    ]
    proc = subprocess.run(
        command,
        cwd=ROOT,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=timeout,
    )
    elapsed, rss = parse_time_output(proc.stderr)
    if proc.returncode:
        raise RuntimeError(f"simulation {model} failed: {proc.stderr[-2000:]}")
    result = json.loads(proc.stdout)
    result.update({"repetition": repetition, "wall_sec": elapsed, "rss_kb": rss})
    return result


def save_jsonl(path: Path, rows: list[dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8") as handle:
        for row in rows:
            handle.write(json.dumps(row, sort_keys=True) + "\n")


def median_value(rows: list[dict], field: str):
    values = [row[field] for row in rows if row.get(field) is not None]
    return statistics.median(values) if values else None


def assert_priority_model_parity(rows: list[dict]) -> None:
    fields = [
        "state_valid",
        "state_invalid",
        "state_not-found",
        "action_deny",
        "action_deprefer",
        "action_tag",
        "action_accept",
        "decision_priority_100",
        "decision_priority_50",
        "decision_priority_10",
        "decision_priority_0",
    ]
    representative = {model: next(row for row in rows if row["model"] == model) for model in ("A", "B", "C")}
    for field in fields:
        values = {model: representative[model][field] for model in representative}
        if len(set(values.values())) != 1:
            raise AssertionError(f"A/B/C parity failure for {field}: {values}")


def write_summary(
    manifest: dict,
    payloads: dict,
    config_runs: list[dict],
    simulation_runs: list[dict],
) -> None:
    assert_priority_model_parity(simulation_runs)
    fields = [
        "model",
        "description",
        "rtr_sessions",
        "validation_tables",
        "rtr_protocol_modified",
        "router_modified",
        "l1_vrps",
        "l2_vrps",
        "l3_vrps",
        "total_validation_records",
        "config_bytes",
        "config_parse_median_sec",
        "config_parse_peak_rss_kb",
        "rtr_payload_bytes",
        "config_plus_payload_bytes",
        "simulation_wall_median_sec",
        "load_median_sec",
        "index_median_sec",
        "lookup_median_sec",
        "simulation_peak_rss_kb",
        "routes",
        "state_valid",
        "state_invalid",
        "state_not-found",
        "action_deny",
        "action_deprefer",
        "action_tag",
        "action_accept",
        "decision_priority_100",
        "decision_priority_50",
        "decision_priority_10",
        "decision_priority_0",
    ]
    metadata = {
        "R": ("ROA-only current RPKI baseline", 1, "1 standard ROV table", "No", "No"),
        "A": ("Source-separated tables / sets", 1, "3 source-separated tables", "No", "Minimal policy/config only"),
        "B": ("Session-priority merge", 3, "1 merged priority table", "No", "Yes"),
        "C": ("RTR metadata priority", 1, "1 merged priority table", "Yes (PoC)", "Yes"),
    }
    rows = []
    for model in MODELS:
        config = [row for row in config_runs if row["model"] == model]
        simulations = [row for row in simulation_runs if row["model"] == model]
        representative = simulations[0]
        description, sessions, tables, rtr_change, router_change = metadata[model]
        config_bytes = manifest["config_bytes"][model]
        payload_bytes = payloads["model_payload_bytes"][model]
        row = {
            "model": model,
            "description": description,
            "rtr_sessions": sessions,
            "validation_tables": tables,
            "rtr_protocol_modified": rtr_change,
            "router_modified": router_change,
            "l1_vrps": representative["l1_vrps"],
            "l2_vrps": representative["l2_vrps"],
            "l3_vrps": representative["l3_vrps"],
            "total_validation_records": representative["l1_vrps"] + representative["l2_vrps"] + representative["l3_vrps"],
            "config_bytes": config_bytes,
            "config_parse_median_sec": median_value(config, "elapsed_sec"),
            "config_parse_peak_rss_kb": max(row["rss_kb"] for row in config if row["rss_kb"] is not None),
            "rtr_payload_bytes": payload_bytes,
            "config_plus_payload_bytes": config_bytes + payload_bytes,
            "simulation_wall_median_sec": median_value(simulations, "wall_sec"),
            "load_median_sec": median_value(simulations, "load_sec"),
            "index_median_sec": median_value(simulations, "index_sec"),
            "lookup_median_sec": median_value(simulations, "lookup_sec"),
            "simulation_peak_rss_kb": max(row["rss_kb"] for row in simulations if row["rss_kb"] is not None),
            "routes": representative["routes"],
        }
        for field in fields[21:]:
            row[field] = representative[field]
        rows.append(row)

    with (RESULTS / "summary.csv").open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    write_text(RESULTS / "summary.json", json.dumps(rows, indent=2) + "\n")


def run_all(repetitions: int) -> None:
    RESULTS.mkdir(parents=True, exist_ok=True)
    print("== generate four model configurations", flush=True)
    manifest = generate_configs()
    print("== build IPv4/IPv6 RTR payloads", flush=True)
    payloads = build_rtr_payloads()

    config_runs = []
    for repetition in range(1, repetitions + 1):
        for model in MODELS:
            print(f"== config parse {model}, repetition {repetition}/{repetitions}", flush=True)
            result = run_config_parse(model, repetition)
            if not result["ok"]:
                raise RuntimeError(f"config parse failed for {model}: {result['stderr_tail']}")
            config_runs.append(result)
    save_jsonl(RESULTS / "config_parse_runs.jsonl", config_runs)

    simulation_runs = []
    for repetition in range(1, repetitions + 1):
        for model in MODELS:
            print(f"== validation simulation {model}, repetition {repetition}/{repetitions}", flush=True)
            simulation_runs.append(run_simulation(model, repetition))
    save_jsonl(RESULTS / "validation_runs.jsonl", simulation_runs)
    write_summary(manifest, payloads, config_runs, simulation_runs)
    print(f"Wrote {RESULTS / 'summary.csv'}", flush=True)


def main() -> None:
    parser = argparse.ArgumentParser()
    subparsers = parser.add_subparsers(dest="command", required=True)
    run_parser = subparsers.add_parser("run")
    run_parser.add_argument("--repetitions", type=int, default=3)
    worker_parser = subparsers.add_parser("simulate-worker")
    worker_parser.add_argument("--model", choices=MODELS, required=True)
    args = parser.parse_args()

    if args.command == "run":
        run_all(args.repetitions)
    else:
        print(json.dumps(simulate_worker(args.model), sort_keys=True))


if __name__ == "__main__":
    main()
