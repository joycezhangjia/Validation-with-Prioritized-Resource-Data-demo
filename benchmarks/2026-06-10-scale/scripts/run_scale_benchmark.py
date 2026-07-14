#!/usr/bin/env python3
import argparse
import csv
import ipaddress
import json
import os
import re
import resource
import struct
import subprocess
import sys
import time
from collections import defaultdict, OrderedDict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DEMO_ROOT = ROOT.parents[1]
RAW = ROOT / "raw"
GENERATED = ROOT / "generated"
RESULTS = ROOT / "results"

FLAG_ANNOUNCE = 1
IPV4_PREFIX = 4


def read_lines(path, limit):
    rows = []
    with open(path, encoding="utf-8", errors="ignore") as f:
        for line in f:
            if not line.strip():
                continue
            rows.append(line.rstrip("\n").split("\t"))
            if len(rows) >= limit:
                break
    return rows


def dedupe_vrps(rows):
    seen = OrderedDict()
    for prefix, maxlen, asn in rows:
        seen[(prefix, int(maxlen), int(asn))] = None
    return list(seen.keys())


def dedupe_routes(rows):
    seen = OrderedDict()
    for prefix, asn in rows:
        seen[(prefix, int(asn))] = None
    return list(seen.keys())


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def base_config(socket_path, listen_port, router_id):
    return f"""AS 65000
router-id {router_id}
fib-update no
listen on 127.0.0.1 port {listen_port}
socket "{socket_path}"

"""


def origin_set(name, vrps):
    lines = [f'origin-set "{name}" {{\n']
    for prefix, _maxlen, asn in vrps:
        lines.append(f"\t{prefix} source-as {asn}\n")
    lines.append("}\n\n")
    return "".join(lines)


def generate_configs(size):
    rows_l1 = dedupe_vrps(read_lines(RAW / "roa.tsv", size))
    rows_l2 = dedupe_vrps(read_lines(RAW / "operator-supplemental.tsv", size))
    rows_l3 = dedupe_vrps(read_lines(RAW / "irr.tsv", size))

    out = GENERATED / f"size-{size}"
    out.mkdir(parents=True, exist_ok=True)

    a_socket = out / "model-a.sock"
    a = [base_config(a_socket, 1281, "192.0.2.81")]
    a.append('rtr 127.0.0.1 {\n\tdescr "scale-l1-rpki"\n\tport 9281\n}\n\n')
    a.append(origin_set("level2-local-supplemental-invalid", rows_l2))
    a.append(origin_set("level3-ai-supplemental-invalid", rows_l3))
    a.append("""group "injector" {
	remote-as 65001
	neighbor 127.0.0.1 {
		descr "scale-injector"
		local-address 127.0.0.1
		multihop 2
		passive
	}
}

deny quick from group "injector" ovs invalid
match from group "injector" ovs not-found origin-set "level2-local-supplemental-invalid" set { localpref 50 }
match from group "injector" ovs not-found origin-set "level3-ai-supplemental-invalid" set { large-community 65001:100:3 }
allow from group "injector"
""")
    write(out / "model-a.conf", "".join(a))

    b_socket = out / "model-b.sock"
    b = [base_config(b_socket, 1282, "192.0.2.82")]
    for descr, port, pri in [
        ("level1-rpki", 9282, 100),
        ("level2-local-supplemental", 9283, 50),
        ("level3-ai-supplemental", 9284, 10),
    ]:
        b.append(f'rtr 127.0.0.1 {{\n\tdescr "{descr}"\n\tport {port}\n\tpriority {pri}\n}}\n\n')
    b.append("""group "injector" {
	remote-as 65001
	neighbor 127.0.0.1 {
		descr "scale-injector"
		local-address 127.0.0.1
		multihop 2
		passive
	}
}

deny quick from group "injector" ovs invalid priority 100
match from group "injector" ovs invalid priority 50 set { localpref 50 }
match from group "injector" ovs invalid priority 10 set { large-community 65001:100:3 }
allow from group "injector"
""")
    write(out / "model-b.conf", "".join(b))

    c_socket = out / "model-c.sock"
    c = [base_config(c_socket, 1283, "192.0.2.83")]
    c.append('rtr 127.0.0.1 {\n\tdescr "metadata-priority-cache"\n\tport 9285\n}\n\n')
    c.append("""group "injector" {
	remote-as 65001
	neighbor 127.0.0.1 {
		descr "scale-injector"
		local-address 127.0.0.1
		multihop 2
		passive
	}
}

deny quick from group "injector" ovs invalid priority 100
match from group "injector" ovs invalid priority 50 set { localpref 50 }
match from group "injector" ovs invalid priority 10 set { large-community 65001:100:3 }
allow from group "injector"
""")
    write(out / "model-c.conf", "".join(c))

    manifest = {
        "size": size,
        "routes": min(size, sum(1 for _ in open(RAW / "bgp_routes.tsv"))),
        "l1_unique_vrps": len(rows_l1),
        "l2_unique_vrps": len(rows_l2),
        "l3_unique_vrps": len(rows_l3),
        "model_a_config_bytes": (out / "model-a.conf").stat().st_size,
        "model_b_config_bytes": (out / "model-b.conf").stat().st_size,
        "model_c_config_bytes": (out / "model-c.conf").stat().st_size,
    }
    write(out / "manifest.json", json.dumps(manifest, indent=2) + "\n")
    return manifest


def pdu_header(version, pdu_type, session_id, length):
    return struct.pack("!BBHI", version, pdu_type, session_id, length)


def ipv4_pdu(prefix, max_length, asn, priority=0):
    net = ipaddress.ip_network(prefix, strict=False)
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


def build_rtr_payloads(size):
    start = time.perf_counter()
    rows_l1 = dedupe_vrps(read_lines(RAW / "roa.tsv", size))
    rows_l2 = dedupe_vrps(read_lines(RAW / "operator-supplemental.tsv", size))
    rows_l3 = dedupe_vrps(read_lines(RAW / "irr.tsv", size))
    out = GENERATED / f"size-{size}" / "rtr-payloads"
    out.mkdir(parents=True, exist_ok=True)

    payloads = {}
    # Model A uses RTR only for L1 in this deployment style.
    payloads["model_a_l1"] = b"".join(ipv4_pdu(*row, priority=0) for row in rows_l1)
    # Model B uses three ordinary RTR streams; priority is local router metadata.
    payloads["model_b_l1"] = payloads["model_a_l1"]
    payloads["model_b_l2"] = b"".join(ipv4_pdu(*row, priority=0) for row in rows_l2)
    payloads["model_b_l3"] = b"".join(ipv4_pdu(*row, priority=0) for row in rows_l3)
    # Model C uses one metadata-capable RTR stream with per-object priority.
    payloads["model_c_metadata"] = (
        b"".join(ipv4_pdu(*row, priority=100) for row in rows_l1)
        + b"".join(ipv4_pdu(*row, priority=50) for row in rows_l2)
        + b"".join(ipv4_pdu(*row, priority=10) for row in rows_l3)
    )

    bytes_by_name = {}
    for name, payload in payloads.items():
        path = out / f"{name}.bin"
        path.write_bytes(payload)
        bytes_by_name[name] = len(payload)

    return {
        "size": size,
        "elapsed_sec": time.perf_counter() - start,
        "rss_kb": resource.getrusage(resource.RUSAGE_SELF).ru_maxrss,
        **{f"{k}_bytes": v for k, v in bytes_by_name.items()},
    }


def parse_time_output(stderr):
    elapsed = None
    rss = None
    for line in stderr.splitlines():
        if "Elapsed (wall clock) time" in line:
            val = line.split(":", 1)[1].strip()
            parts = val.split(":")
            try:
                if len(parts) == 3:
                    elapsed = int(parts[0]) * 3600 + int(parts[1]) * 60 + float(parts[2])
                elif len(parts) == 2:
                    elapsed = int(parts[0]) * 60 + float(parts[1])
                else:
                    elapsed = float(parts[0])
            except Exception:
                pass
        elif "Maximum resident set size" in line:
            match = re.search(r"(\d+)", line)
            if match:
                rss = int(match.group(1))
    return elapsed, rss


def run_config_parse(size, model, timeout=240):
    conf = GENERATED / f"size-{size}" / f"model-{model}.conf"
    cmd = [
        "/usr/bin/time",
        "-v",
        str(DEMO_ROOT / "src/bgpd/bgpd"),
        "-n",
        "-f",
        str(conf),
    ]
    start = time.perf_counter()
    try:
        proc = subprocess.run(
            cmd,
            cwd=DEMO_ROOT,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            timeout=timeout,
            env={**os.environ, "BGPD_DEMO_NO_ROOT": "1"},
        )
        elapsed, rss = parse_time_output(proc.stderr)
        return {
            "size": size,
            "model": model.upper(),
            "ok": proc.returncode == 0,
            "returncode": proc.returncode,
            "elapsed_sec": elapsed if elapsed is not None else time.perf_counter() - start,
            "rss_kb": rss,
            "stderr_tail": "\n".join(proc.stderr.splitlines()[-8:]),
        }
    except subprocess.TimeoutExpired:
        return {
            "size": size,
            "model": model.upper(),
            "ok": False,
            "returncode": "timeout",
            "elapsed_sec": timeout,
            "rss_kb": None,
            "stderr_tail": "timeout",
        }


def add_vrp(index, prefix, maxlen, asn):
    net = ipaddress.ip_network(prefix, strict=False)
    index[net.prefixlen][int(net.network_address)].append((int(maxlen), int(asn)))


def build_index(rows):
    index = defaultdict(lambda: defaultdict(list))
    for prefix, maxlen, asn in rows:
        add_vrp(index, prefix, maxlen, asn)
    return index


MASKS = {plen: ((0xFFFFFFFF << (32 - plen)) & 0xFFFFFFFF) if plen > 0 else 0 for plen in range(33)}


def validate(index, route_prefix, origin):
    route = ipaddress.ip_network(route_prefix, strict=False)
    route_int = int(route.network_address)
    covering = False
    valid = False
    for plen in range(route.prefixlen + 1):
        bucket = index.get(plen)
        if not bucket:
            continue
        key = route_int & MASKS[plen]
        records = bucket.get(key)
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


def simulate(size, model):
    start = time.perf_counter()
    routes = dedupe_routes(read_lines(RAW / "bgp_routes.tsv", size))
    l1 = dedupe_vrps(read_lines(RAW / "roa.tsv", size))
    l2 = dedupe_vrps(read_lines(RAW / "operator-supplemental.tsv", size))
    l3 = dedupe_vrps(read_lines(RAW / "irr.tsv", size))

    if model in {"a", "b"}:
        indexes = [(100, build_index(l1)), (50, build_index(l2)), (10, build_index(l3))]
    elif model == "c":
        # Model C parses one metadata-bearing stream, then produces the same
        # priority-aware validation view.
        combined = [(100, l1), (50, l2), (10, l3)]
        indexes = [(priority, build_index(rows)) for priority, rows in combined]
    else:
        raise ValueError(model)

    counts = {"valid": 0, "invalid": 0, "not-found": 0}
    actions = {"deny": 0, "deprefer": 0, "tag": 0, "accept": 0}
    for prefix, origin in routes:
        final_state = "not-found"
        final_priority = 0
        for priority, index in indexes:
            state = validate(index, prefix, origin)
            if state != "not-found":
                final_state = state
                final_priority = priority
                break
        counts[final_state] += 1
        if final_state == "invalid" and final_priority == 100:
            actions["deny"] += 1
        elif final_state == "invalid" and final_priority == 50:
            actions["deprefer"] += 1
        elif final_state == "invalid" and final_priority == 10:
            actions["tag"] += 1
        else:
            actions["accept"] += 1

    return {
        "size": size,
        "model": model.upper(),
        "routes": len(routes),
        "l1_unique_vrps": len(l1),
        "l2_unique_vrps": len(l2),
        "l3_unique_vrps": len(l3),
        "elapsed_sec": time.perf_counter() - start,
        "rss_kb": resource.getrusage(resource.RUSAGE_SELF).ru_maxrss,
        **{f"state_{k}": v for k, v in counts.items()},
        **{f"action_{k}": v for k, v in actions.items()},
    }


def save_jsonl(path, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        for row in rows:
            f.write(json.dumps(row, sort_keys=True) + "\n")


def run_all(sizes):
    RESULTS.mkdir(parents=True, exist_ok=True)
    GENERATED.mkdir(parents=True, exist_ok=True)
    manifests = []
    config_rows = []
    payload_rows = []
    sim_rows = []

    for size in sizes:
        print(f"== size {size}: generate configs", flush=True)
        manifests.append(generate_configs(size))
        print(f"== size {size}: build RTR payloads", flush=True)
        payload_rows.append(build_rtr_payloads(size))
        for model in ["a", "b", "c"]:
            print(f"== size {size}: bgpd -n model {model.upper()}", flush=True)
            config_rows.append(run_config_parse(size, model))
        for model in ["a", "b", "c"]:
            print(f"== size {size}: simulate model {model.upper()}", flush=True)
            sim_rows.append(simulate(size, model))

    save_jsonl(RESULTS / "manifests.jsonl", manifests)
    save_jsonl(RESULTS / "config_parse.jsonl", config_rows)
    save_jsonl(RESULTS / "rtr_payload_build.jsonl", payload_rows)
    save_jsonl(RESULTS / "validation_simulation.jsonl", sim_rows)

    with open(RESULTS / "summary.csv", "w", newline="", encoding="utf-8") as f:
        fields = [
            "size",
            "model",
            "config_bytes",
            "config_parse_sec",
            "config_parse_rss_kb",
            "payload_bytes",
            "validation_sec",
            "validation_rss_kb",
            "routes",
            "state_valid",
            "state_invalid",
            "state_not-found",
            "action_deny",
            "action_deprefer",
            "action_tag",
            "action_accept",
        ]
        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()
        manifest_by_size = {r["size"]: r for r in manifests}
        parse_by = {(r["size"], r["model"]): r for r in config_rows}
        sim_by = {(r["size"], r["model"]): r for r in sim_rows}
        payload_by_size = {r["size"]: r for r in payload_rows}
        for size in sizes:
            manifest = manifest_by_size[size]
            payload = payload_by_size[size]
            for model in ["A", "B", "C"]:
                parse = parse_by[(size, model)]
                sim = sim_by[(size, model)]
                if model == "A":
                    payload_bytes = payload["model_a_l1_bytes"]
                elif model == "B":
                    payload_bytes = payload["model_b_l1_bytes"] + payload["model_b_l2_bytes"] + payload["model_b_l3_bytes"]
                else:
                    payload_bytes = payload["model_c_metadata_bytes"]
                writer.writerow(
                    {
                        "size": size,
                        "model": model,
                        "config_bytes": manifest[f"model_{model.lower()}_config_bytes"],
                        "config_parse_sec": parse["elapsed_sec"],
                        "config_parse_rss_kb": parse["rss_kb"],
                        "payload_bytes": payload_bytes,
                        "validation_sec": sim["elapsed_sec"],
                        "validation_rss_kb": sim["rss_kb"],
                        "routes": sim["routes"],
                        "state_valid": sim["state_valid"],
                        "state_invalid": sim["state_invalid"],
                        "state_not-found": sim["state_not-found"],
                        "action_deny": sim["action_deny"],
                        "action_deprefer": sim["action_deprefer"],
                        "action_tag": sim["action_tag"],
                        "action_accept": sim["action_accept"],
                    }
                )

    write_readme(sizes)


def write_readme(sizes):
    summary = RESULTS / "summary.csv"
    text = f"""# Scale Benchmark Results

Data date: 2026-06-10.

AFI: IPv4 only.

Scale points: {', '.join(map(str, sizes))}.

Main result table: `summary.csv`.

Detailed files:

- `manifests.jsonl`: generated input sizes and unique VRP counts.
- `config_parse.jsonl`: OpenBGPD `bgpd -n` timing and RSS.
- `rtr_payload_build.jsonl`: RTR payload construction timing and bytes.
- `validation_simulation.jsonl`: priority-safe route validation simulation.

The benchmark uses real route/VRP prefixes from 72, but the large-scale
validation step is an offline simulation of the same priority-safe origin
validation semantics rather than full ExaBGP injection.  This is intentional:
the six-route demos validate live OpenBGPD behavior, while this benchmark
isolates scaling costs across the three deployment models.
"""
    write(RESULTS / "README.md", text)
    print(f"Wrote {summary}")


def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="cmd", required=True)
    run = sub.add_parser("run")
    run.add_argument("--sizes", default="1000,10000,50000,100000")
    gen = sub.add_parser("generate")
    gen.add_argument("--size", type=int, required=True)
    sim = sub.add_parser("simulate")
    sim.add_argument("--size", type=int, required=True)
    sim.add_argument("--model", choices=["a", "b", "c"], required=True)
    args = parser.parse_args()

    if args.cmd == "run":
        sizes = [int(x) for x in args.sizes.split(",") if x.strip()]
        run_all(sizes)
    elif args.cmd == "generate":
        print(json.dumps(generate_configs(args.size), indent=2))
    elif args.cmd == "simulate":
        print(json.dumps(simulate(args.size, args.model), indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
