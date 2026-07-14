#!/usr/bin/env python3
"""Minimal RTR cache server carrying per-VRP priority metadata.

This Model C PoC reuses the reserved "zero" byte in IPv4 Prefix PDUs as a
priority byte.  That is deliberately not standards-compliant; it exists only to
exercise the router-side behavior of an RTR metadata/tagging extension.
"""

import argparse
import ipaddress
import json
import re
import socket
import struct
import time


SERIAL_QUERY = 1
RESET_QUERY = 2
CACHE_RESPONSE = 3
IPV4_PREFIX = 4
END_OF_DATA = 7
CACHE_RESET = 8

FLAG_ANNOUNCE = 1


def pdu_header(version, pdu_type, session_id, length):
    return struct.pack("!BBHI", version, pdu_type, session_id, length)


def cache_response(version, session_id):
    return pdu_header(version, CACHE_RESPONSE, session_id, 8)


def ipv4_prefix_pdu(version, prefix, max_length, asn, priority):
    net = ipaddress.ip_network(prefix, strict=False)
    if net.version != 4:
        raise ValueError(f"IPv6 prefix is not supported by this demo: {prefix}")
    priority = int(priority)
    if priority < 0 or priority > 255:
        raise ValueError(f"priority must be in [0,255]: {priority}")
    return (
        pdu_header(version, IPV4_PREFIX, 0, 20)
        + struct.pack(
            "!BBBBII",
            FLAG_ANNOUNCE,
            net.prefixlen,
            int(max_length),
            priority,
            int(net.network_address),
            int(asn),
        )
    )


def end_of_data(version, session_id, serial):
    return (
        pdu_header(version, END_OF_DATA, session_id, 24)
        + struct.pack("!IIII", serial, 3600, 600, 7200)
    )


def cache_reset(version):
    return pdu_header(version, CACHE_RESET, 0, 8)


def normalize_asn(value):
    if isinstance(value, int):
        return value
    match = re.fullmatch(r"AS(\d+)", str(value).strip(), re.IGNORECASE)
    if match:
        return int(match.group(1))
    return int(value)


def load_vrps(path):
    with open(path, encoding="utf-8") as f:
        data = json.load(f)
    vrps = []
    for item in data.get("roas", []):
        net = ipaddress.ip_network(item["prefix"], strict=False)
        if net.version != 4:
            continue
        vrps.append(
            {
                "source": item.get("source", "unknown"),
                "priority": int(item.get("priority", 0)),
                "prefix": str(net),
                "maxLength": int(item["maxLength"]),
                "asn": normalize_asn(item["asn"]),
            }
        )
    return vrps


def recv_exact(conn, n):
    chunks = []
    remaining = n
    while remaining:
        chunk = conn.recv(remaining)
        if not chunk:
            return None
        chunks.append(chunk)
        remaining -= len(chunk)
    return b"".join(chunks)


def send_snapshot(conn, version, session_id, serial, vrps):
    parts = [cache_response(version, session_id)]
    parts.extend(
        ipv4_prefix_pdu(
            version,
            v["prefix"],
            v["maxLength"],
            v["asn"],
            v["priority"],
        )
        for v in vrps
    )
    parts.append(end_of_data(version, session_id, serial))
    conn.sendall(b"".join(parts))


def send_no_change(conn, version, session_id, serial):
    conn.sendall(cache_response(version, session_id) + end_of_data(version, session_id, serial))


def serve(args):
    vrps = load_vrps(args.json)
    print(f"metadata RTR cache loaded {len(vrps)} IPv4 VRPs from {args.json}", flush=True)
    for v in vrps:
        print(
            f"  priority={v['priority']:3d} source={v['source']} "
            f"{v['prefix']} maxlen={v['maxLength']} AS{v['asn']}",
            flush=True,
        )

    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind((args.host, args.port))
        server.listen(5)
        print(f"metadata RTR cache listening on {args.host}:{args.port}", flush=True)
        while True:
            conn, peer = server.accept()
            with conn:
                print(f"client connected: {peer}", flush=True)
                while True:
                    hdr = recv_exact(conn, 8)
                    if hdr is None:
                        print("client disconnected", flush=True)
                        break
                    version, pdu_type, _session_or_error, length = struct.unpack("!BBHI", hdr)
                    payload = recv_exact(conn, length - 8) if length > 8 else b""
                    if payload is None:
                        break
                    print(f"received pdu type={pdu_type} version={version} length={length}", flush=True)
                    try:
                        if pdu_type == RESET_QUERY:
                            send_snapshot(conn, version, args.session_id, args.serial, vrps)
                        elif pdu_type == SERIAL_QUERY:
                            requested_serial = struct.unpack("!I", payload)[0] if len(payload) == 4 else None
                            if requested_serial == args.serial:
                                send_no_change(conn, version, args.session_id, args.serial)
                            else:
                                send_snapshot(conn, version, args.session_id, args.serial, vrps)
                        else:
                            conn.sendall(cache_reset(version))
                    except BrokenPipeError:
                        print("client disconnected during send", flush=True)
                        break
                    time.sleep(0.1)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--json", required=True)
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8341)
    parser.add_argument("--session-id", type=int, default=8341)
    parser.add_argument("--serial", type=int, default=1)
    serve(parser.parse_args())


if __name__ == "__main__":
    main()
