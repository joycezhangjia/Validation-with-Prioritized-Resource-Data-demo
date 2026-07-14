#!/usr/bin/env python3
import csv
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / "results"


def fmt_mb(bytes_value):
    return f"{bytes_value / 1024 / 1024:.2f} MB"


rows = []
with open(RESULTS / "summary.csv", newline="", encoding="utf-8") as f:
    for row in csv.DictReader(f):
        row["size"] = int(row["size"])
        row["config_bytes"] = int(row["config_bytes"])
        row["config_parse_sec"] = float(row["config_parse_sec"])
        row["payload_bytes"] = int(row["payload_bytes"])
        row["validation_sec"] = float(row["validation_sec"])
        row["validation_rss_kb"] = int(row["validation_rss_kb"])
        row["routes"] = int(row["routes"])
        rows.append(row)

sizes = sorted({r["size"] for r in rows})
by = {(r["size"], r["model"]): r for r in rows}
max_size = max(sizes)

report = []
report.append("# 2026-06-10 Scale Benchmark Analysis\n")
report.append("## Scope\n")
report.append("- Source data: 72 `/mnt/demo/multi_source_data/2026-06-10`, read-only.\n")
report.append("- Benchmark host: 67 `/home/zj/prioritized-validation/demo/benchmarks/2026-06-10-scale`.\n")
report.append("- AFI: IPv4 only in this first scale benchmark.\n")
report.append("- Scale points: " + ", ".join(map(str, sizes)) + " routes and per-level validation objects.\n")
report.append("- Models use the same route sample and the same L1/L2/L3 validation samples.\n\n")

report.append("## Key Findings\n")
a = by[(max_size, "A")]
b = by[(max_size, "B")]
c = by[(max_size, "C")]
report.append(
    f"- At {max_size:,} routes, Model A generated a {fmt_mb(a['config_bytes'])} OpenBGPD config, "
    f"while Model B/C configs stayed below 1 KB.\n"
)
report.append(
    f"- Model A config parsing increased to {a['config_parse_sec']:.3f}s and {int(a['config_parse_rss_kb'])/1024:.1f} MB RSS; "
    f"Model B/C remained around {b['config_parse_sec']:.3f}s/{c['config_parse_sec']:.3f}s.\n"
)
report.append(
    f"- Validation simulation time was similar across models at {max_size:,} routes: "
    f"A {a['validation_sec']:.2f}s, B {b['validation_sec']:.2f}s, C {c['validation_sec']:.2f}s. "
    "This indicates the deployment model mainly changes input/config handling, not the core priority-safe validation cost.\n"
)
report.append(
    f"- Model B and C carry all three validation levels through RTR-like inputs ({fmt_mb(b['payload_bytes'])}); "
    f"Model A carries only L1 via RTR ({fmt_mb(a['payload_bytes'])}) and shifts L2/L3 into router policy/config.\n\n"
)

report.append("## Summary Table\n\n")
report.append("| Size | Model | Config | Config parse | RTR-like payload | Validation time | Result states |\n")
report.append("| ---: | :---: | ---: | ---: | ---: | ---: | --- |\n")
for size in sizes:
    for model in ["A", "B", "C"]:
        r = by[(size, model)]
        states = f"V={r['state_valid']}, I={r['state_invalid']}, N={r['state_not-found']}"
        report.append(
            f"| {size:,} | {model} | {fmt_mb(r['config_bytes'])} | "
            f"{r['config_parse_sec']:.3f}s | {fmt_mb(r['payload_bytes'])} | "
            f"{r['validation_sec']:.2f}s | {states} |\n"
        )

report.append("\n## Interpretation\n")
report.append("- Model A is attractive for deployment because it avoids protocol/router-core changes, but large L2/L3 inputs make router configuration grow linearly.\n")
report.append("- Model B keeps RTR payload unchanged and avoids config growth, but requires router implementation changes to preserve decisive priority in validation/filter/show paths.\n")
report.append("- Model C has similar runtime validation behavior to Model B, but moves priority into RTR metadata; this improves per-object expressiveness at the cost of protocol compatibility work.\n")
report.append("- The six-route live demos should be used to show behavior; this benchmark should be used to discuss scaling trade-offs.\n")

(RESULTS / "scale-analysis.md").write_text("".join(report), encoding="utf-8")
print(RESULTS / "scale-analysis.md")
