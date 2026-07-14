#!/usr/bin/env python3
"""Stream the 2026-06-10 benchmark inputs from the read-only data host."""

from __future__ import annotations

import argparse
import ipaddress
import json
import subprocess
from contextlib import contextmanager
from pathlib import Path

import ijson


DATE = "2026-06-10"
BASE = f"/mnt/demo/multi_source_data/{DATE}"
SOURCES = {
    "roa": f"{BASE}/roa_data/{DATE}-0000",
    "routes": f"{BASE}/bgp_route/checklog/total/total-json-20260610-nopch.json",
    "irr4": f"{BASE}/irr_data/irr-route-total-{DATE}",
    "irr6": f"{BASE}/irr_data/irr-route6-total-{DATE}",
}


def normalize_asn(value: object) -> int:
    text = str(value).strip().upper()
    if text.startswith("AS"):
        text = text[2:]
    return int(text)


def normalize_prefix(value: object) -> str:
    return str(ipaddress.ip_network(str(value).strip(), strict=False))


@contextmanager
def remote_stream(host: str, port: int, path: str):
    proc = subprocess.Popen(
        ["ssh", "-p", str(port), host, "cat", path],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    assert proc.stdout is not None
    try:
        yield proc.stdout
    finally:
        proc.stdout.close()
        stderr = proc.stderr.read().decode("utf-8", errors="replace") if proc.stderr else ""
        returncode = proc.wait()
        # A limited sample intentionally closes `cat` before EOF; OpenSSH may
        # report that normal broken-pipe case as a silent non-zero exit.
        if returncode and stderr.strip():
            raise RuntimeError(f"ssh cat failed for {path}: {stderr.strip()}")


def vrp_tuple(item: dict) -> tuple[str, int, int]:
    prefix = normalize_prefix(item["prefix"])
    maxlen = int(item.get("maxLength", item.get("max_length", ipaddress.ip_network(prefix).prefixlen)))
    return prefix, maxlen, normalize_asn(item["asn"])


def extract_json_vrps(host: str, port: int, source: str, output: Path, limit: int | None) -> dict:
    seen: set[tuple[str, int, int]] = set()
    total_input = 0
    duplicates = 0
    invalid = 0
    afi = {"ipv4": 0, "ipv6": 0}
    output.parent.mkdir(parents=True, exist_ok=True)
    with remote_stream(host, port, source) as stream, output.open("w", encoding="utf-8") as out:
        for item in ijson.items(stream, "roas.item"):
            total_input += 1
            try:
                row = vrp_tuple(item)
            except (KeyError, TypeError, ValueError):
                invalid += 1
                continue
            if row in seen:
                duplicates += 1
                continue
            seen.add(row)
            prefix, maxlen, asn = row
            afi["ipv4" if ipaddress.ip_network(prefix).version == 4 else "ipv6"] += 1
            out.write(f"{prefix}\t{maxlen}\t{asn}\n")
            if limit is not None and len(seen) >= limit:
                break
    return {
        "source": source,
        "output": output.name,
        "input_records_read": total_input,
        "selected_unique_records": len(seen),
        "duplicates_skipped": duplicates,
        "invalid_records_skipped": invalid,
        **afi,
    }


def extract_json_vrps_by_afi(
    host: str,
    port: int,
    source: str,
    output: Path,
    target4: int,
    target6: int,
) -> dict:
    seen: set[tuple[str, int, int]] = set()
    total_input = 0
    duplicates = 0
    invalid = 0
    skipped_after_target = 0
    selected = {4: 0, 6: 0}
    targets = {4: target4, 6: target6}
    output.parent.mkdir(parents=True, exist_ok=True)
    with remote_stream(host, port, source) as stream, output.open("w", encoding="utf-8") as out:
        for item in ijson.items(stream, "roas.item"):
            total_input += 1
            try:
                row = vrp_tuple(item)
                version = ipaddress.ip_network(row[0]).version
            except (KeyError, TypeError, ValueError):
                invalid += 1
                continue
            if selected[version] >= targets[version]:
                skipped_after_target += 1
                continue
            if row in seen:
                duplicates += 1
                continue
            seen.add(row)
            prefix, maxlen, asn = row
            selected[version] += 1
            out.write(f"{prefix}\t{maxlen}\t{asn}\n")
            if all(selected[version] >= targets[version] for version in (4, 6)):
                break
    return {
        "source": source,
        "output": output.name,
        "input_records_read": total_input,
        "selected_unique_records": len(seen),
        "duplicates_skipped": duplicates,
        "invalid_records_skipped": invalid,
        "records_skipped_after_afi_target": skipped_after_target,
        "ipv4": selected[4],
        "ipv6": selected[6],
        "address_family_targets_match_route_sample": True,
    }


def extract_routes(host: str, port: int, source: str, output: Path, limit: int) -> dict:
    seen: set[tuple[str, int]] = set()
    total_input = 0
    duplicates = 0
    invalid = 0
    afi = {"ipv4": 0, "ipv6": 0}
    output.parent.mkdir(parents=True, exist_ok=True)
    with remote_stream(host, port, source) as stream, output.open("w", encoding="utf-8") as out:
        for item in ijson.items(stream, "routes.item"):
            total_input += 1
            try:
                row = (normalize_prefix(item["prefix"]), normalize_asn(item["asn"]))
            except (KeyError, TypeError, ValueError):
                invalid += 1
                continue
            if row in seen:
                duplicates += 1
                continue
            seen.add(row)
            prefix, asn = row
            afi["ipv4" if ipaddress.ip_network(prefix).version == 4 else "ipv6"] += 1
            out.write(f"{prefix}\t{asn}\n")
            if len(seen) >= limit:
                break
    return {
        "source": source,
        "output": output.name,
        "input_records_read": total_input,
        "selected_unique_records": len(seen),
        "duplicates_skipped": duplicates,
        "invalid_records_skipped": invalid,
        **afi,
    }


def extract_irr_file(
    host: str,
    port: int,
    source: str,
    output_handle,
    target: int,
    seen: set[tuple[str, int, int]],
) -> dict:
    selected = 0
    total_input = 0
    duplicates = 0
    invalid = 0
    with remote_stream(host, port, source) as stream:
        for raw in stream:
            total_input += 1
            fields = raw.decode("utf-8", errors="ignore").split()
            if len(fields) < 2:
                invalid += 1
                continue
            try:
                asn = normalize_asn(fields[0])
                prefix = normalize_prefix(fields[1])
                maxlen = ipaddress.ip_network(prefix).prefixlen
                row = (prefix, maxlen, asn)
            except (TypeError, ValueError):
                invalid += 1
                continue
            if row in seen:
                duplicates += 1
                continue
            seen.add(row)
            output_handle.write(f"{prefix}\t{maxlen}\t{asn}\n")
            selected += 1
            if selected >= target:
                break
    return {
        "source": source,
        "target": target,
        "input_records_read": total_input,
        "selected_unique_records": selected,
        "duplicates_skipped": duplicates,
        "invalid_records_skipped": invalid,
    }


def extract_irr(
    host: str,
    port: int,
    source4: str,
    source6: str,
    output: Path,
    target4: int,
    target6: int,
) -> dict:
    seen: set[tuple[str, int, int]] = set()
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("w", encoding="utf-8") as out:
        ipv4 = extract_irr_file(host, port, source4, out, target4, seen)
        ipv6 = extract_irr_file(host, port, source6, out, target6, seen)
    return {
        "output": output.name,
        "selected_unique_records": len(seen),
        "ipv4": ipv4["selected_unique_records"],
        "ipv6": ipv6["selected_unique_records"],
        "address_family_targets_match_route_sample": True,
        "inputs": {"ipv4": ipv4, "ipv6": ipv6},
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="zj@101.6.30.72")
    parser.add_argument("--port", type=int, default=27355)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--sample-size", type=int, default=250_000)
    parser.add_argument(
        "--operator-supplemental-source",
        required=True,
        help="Path on the read-only source host for the operator-supplied validation input.",
    )
    args = parser.parse_args()

    args.output.mkdir(parents=True, exist_ok=True)
    manifest = {
        "date": DATE,
        "method": "streamed over SSH; source host read only",
        "sample_size": args.sample_size,
        "sources": {
            **SOURCES,
            "operator_supplemental": "operator-supplied validation input",
        },
    }

    manifest["routes"] = extract_routes(
        args.host, args.port, SOURCES["routes"], args.output / "bgp_routes.tsv", args.sample_size
    )
    manifest["roa"] = extract_json_vrps(
        args.host, args.port, SOURCES["roa"], args.output / "roa-full.tsv", None
    )
    route4 = manifest["routes"]["ipv4"]
    route6 = manifest["routes"]["ipv6"]
    manifest["operator_supplemental"] = extract_json_vrps_by_afi(
        args.host,
        args.port,
        args.operator_supplemental_source,
        args.output / "operator-supplemental.tsv",
        route4,
        route6,
    )
    manifest["irr"] = extract_irr(
        args.host,
        args.port,
        SOURCES["irr4"],
        SOURCES["irr6"],
        args.output / "irr.tsv",
        route4,
        route6,
    )
    (args.output / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(manifest, indent=2))


if __name__ == "__main__":
    main()
