#!/usr/bin/env python3
"""Write the full-ROA benchmark analysis and publication-ready figures."""

from __future__ import annotations

import csv
import json
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np


ROOT = Path(__file__).resolve().parents[1]
REPO_ROOT = ROOT.parents[1]
RESULTS = ROOT / "results"
IMAGES = REPO_ROOT / "docs" / "images"

MODEL_COLORS = {"R": "#5B6573", "A": "#2F6B9A", "B": "#138A66", "C": "#B04A78"}
STATE_COLORS = {"Valid": "#138A66", "Invalid": "#C43D4E", "NotFound": "#9DA7B3"}
ACTION_COLORS = {"Deny": "#C43D4E", "Deprefer": "#E3A33B", "Audit tag": "#6D5BD0"}


def load_rows() -> dict[str, dict]:
    with (RESULTS / "summary.csv").open(encoding="utf-8") as handle:
        rows = {row["model"]: row for row in csv.DictReader(handle)}
    numeric_fields = {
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
    }
    for row in rows.values():
        for field in numeric_fields:
            row[field] = float(row[field])
    return rows


def style_axes(ax) -> None:
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    ax.spines["left"].set_color("#C7CDD4")
    ax.spines["bottom"].set_color("#C7CDD4")
    ax.tick_params(colors="#4B5563", labelsize=9)
    ax.grid(axis="y", color="#E5E8EC", linewidth=0.8)
    ax.set_axisbelow(True)


def add_bar_labels(ax, bars, formatter) -> None:
    for bar in bars:
        value = bar.get_height()
        ax.text(
            bar.get_x() + bar.get_width() / 2,
            value,
            formatter(value),
            ha="center",
            va="bottom",
            fontsize=9,
            color="#29313D",
        )


def plot_performance(rows: dict[str, dict]) -> None:
    models = ["R", "A", "B", "C"]
    colors = [MODEL_COLORS[model] for model in models]
    fig, axes = plt.subplots(1, 3, figsize=(13.2, 4.2))
    fig.patch.set_facecolor("white")

    metrics = [
        ("simulation_wall_median_sec", "End-to-end simulation", "seconds", lambda value: f"{value:.2f}"),
        ("simulation_peak_rss_kb", "Peak simulation memory", "MiB", lambda value: f"{value:.0f}"),
        ("config_plus_payload_bytes", "Config + RTR payload", "MB", lambda value: f"{value:.1f}"),
    ]
    divisors = [1, 1024, 1_000_000]
    for ax, (field, title, unit, formatter), divisor in zip(axes, metrics, divisors):
        values = [rows[model][field] / divisor for model in models]
        bars = ax.bar(models, values, color=colors, width=0.62)
        ax.set_title(title, fontsize=12, fontweight="bold", color="#242A33", pad=12)
        ax.set_ylabel(unit, fontsize=9, color="#4B5563")
        ax.set_ylim(0, max(values) * 1.22)
        style_axes(ax)
        add_bar_labels(ax, bars, formatter)

    fig.suptitle(
        "Full-ROA benchmark: current RPKI baseline vs. Models A/B/C",
        fontsize=15,
        fontweight="bold",
        color="#20252D",
        y=1.03,
    )
    fig.text(
        0.5,
        -0.01,
        "250,000 routes; R uses 941,946 ROA VRPs; A/B/C add 250,000 operator-supplied and 250,000 IRR-derived records. Median of 3 runs.",
        ha="center",
        fontsize=9,
        color="#596273",
    )
    fig.tight_layout()
    IMAGES.mkdir(parents=True, exist_ok=True)
    fig.savefig(IMAGES / "full-roa-performance.png", dpi=180, bbox_inches="tight", facecolor="white")
    plt.close(fig)


def plot_outcomes(rows: dict[str, dict]) -> None:
    baseline = rows["R"]
    prioritized = rows["A"]
    fig, axes = plt.subplots(1, 2, figsize=(12.6, 4.5))
    fig.patch.set_facecolor("white")

    labels = ["ROA-only", "A/B/C"]
    bottoms = np.zeros(2)
    for state, field in (("Valid", "state_valid"), ("Invalid", "state_invalid"), ("NotFound", "state_not-found")):
        values = np.array([baseline[field], prioritized[field]]) / 250_000 * 100
        axes[0].bar(labels, values, bottom=bottoms, label=state, color=STATE_COLORS[state], width=0.55)
        for index, value in enumerate(values):
            if value >= 2.0:
                axes[0].text(index, bottoms[index] + value / 2, f"{value:.1f}%", ha="center", va="center", fontsize=9, color="white", fontweight="bold")
        bottoms += values
    axes[0].set_title("Validation-state distribution", fontsize=12, fontweight="bold", color="#242A33", pad=12)
    axes[0].set_ylabel("share of 250,000 routes", fontsize=9, color="#4B5563")
    axes[0].set_ylim(0, 100)
    axes[0].legend(frameon=False, ncol=3, loc="upper center", bbox_to_anchor=(0.5, -0.12), fontsize=9)
    style_axes(axes[0])

    actions = ["Deny", "Deprefer", "Audit tag"]
    baseline_values = [baseline["action_deny"], baseline["action_deprefer"], baseline["action_tag"]]
    prioritized_values = [prioritized["action_deny"], prioritized["action_deprefer"], prioritized["action_tag"]]
    x = np.arange(len(actions))
    width = 0.34
    bars1 = axes[1].bar(x - width / 2, baseline_values, width, label="ROA-only", color="#5B6573")
    bars2 = axes[1].bar(x + width / 2, prioritized_values, width, label="A/B/C", color="#138A66")
    axes[1].set_xticks(x, actions)
    axes[1].set_title("Invalid-triggered route actions", fontsize=12, fontweight="bold", color="#242A33", pad=12)
    axes[1].set_ylabel("routes", fontsize=9, color="#4B5563")
    axes[1].set_ylim(0, max(prioritized_values + baseline_values) * 1.25)
    axes[1].legend(frameon=False, ncol=2, loc="upper center", bbox_to_anchor=(0.5, -0.12), fontsize=9)
    style_axes(axes[1])
    add_bar_labels(axes[1], bars1, lambda value: f"{int(value):,}" if value else "0")
    add_bar_labels(axes[1], bars2, lambda value: f"{int(value):,}" if value else "0")

    fig.suptitle(
        "Supplemental data reduces NotFound while preserving action strength by decisive priority",
        fontsize=14,
        fontweight="bold",
        color="#20252D",
        y=1.03,
    )
    fig.tight_layout()
    IMAGES.mkdir(parents=True, exist_ok=True)
    fig.savefig(IMAGES / "full-roa-validation-outcomes.png", dpi=180, bbox_inches="tight", facecolor="white")
    plt.close(fig)


def write_analysis(rows: dict[str, dict]) -> None:
    baseline = rows["R"]
    prioritized = rows["A"]
    record_overhead = (prioritized["total_validation_records"] / baseline["total_validation_records"] - 1) * 100
    notfound_reduction = baseline["state_not-found"] - prioritized["state_not-found"]
    notfound_reduction_pct = notfound_reduction / baseline["state_not-found"] * 100
    b_lookup_improvement = (rows["A"]["lookup_median_sec"] - rows["B"]["lookup_median_sec"]) / rows["A"]["lookup_median_sec"] * 100

    text = f"""# Full-ROA Benchmark Analysis

## Experiment

Data date: **2026-06-10**.

- BGP routes: **250,000** unique routes (**201,145 IPv4**, **48,855 IPv6**).
- L1 authoritative input: **941,946** ROA VRPs (**722,421 IPv4**, **219,525 IPv6**).
- L2 supplemental input: **250,000** operator-supplied records, sampled to the route AFI mix.
- L3 supplemental input: **250,000** IRR-derived records, sampled to the route AFI mix.
- Repetitions: **3** independent processes per model; tables below use median wall time and maximum observed RSS.

The source host was read only. The benchmark streamed the data into reduced TSV inputs on the experiment host. The full extraction manifest is in `../raw/manifest.json`.

## Architectures Compared

| ID | Architecture | RTR sessions | Router-side representation | Required changes |
|---|---|---:|---|---|
| R | Current ROA-only RPKI baseline | 1 | One ordinary ROV table | None |
| A | Source-separated lookup | 1 | One native ROV table plus two `origin-set` inputs | Policy/config only; no RTR change |
| B | Session-priority merge | 3 | One merged priority-aware table | Router change; no RTR change |
| C | RTR metadata priority | 1 | One merged priority-aware table | Router and RTR PoC change |

Model B assigns priority from local RTR-session configuration. Model C obtains the per-record priority from its experimental RTR payload. They intentionally share the same merged-table validation path after ingestion.

## Results

| Metric | ROA-only (R) | Model A | Model B | Model C |
|---|---:|---:|---:|---:|
| Validation records | {int(rows['R']['total_validation_records']):,} | {int(rows['A']['total_validation_records']):,} | {int(rows['B']['total_validation_records']):,} | {int(rows['C']['total_validation_records']):,} |
| OpenBGPD config | {int(rows['R']['config_bytes']):,} B | {rows['A']['config_bytes']/1_000_000:.2f} MB | {int(rows['B']['config_bytes']):,} B | {int(rows['C']['config_bytes']):,} B |
| `bgpd -n` parse median | {rows['R']['config_parse_median_sec']:.4f} s | {rows['A']['config_parse_median_sec']:.3f} s | {rows['B']['config_parse_median_sec']:.4f} s | {rows['C']['config_parse_median_sec']:.4f} s |
| RTR payload | {rows['R']['rtr_payload_bytes']/1_000_000:.2f} MB | {rows['A']['rtr_payload_bytes']/1_000_000:.2f} MB | {rows['B']['rtr_payload_bytes']/1_000_000:.2f} MB | {rows['C']['rtr_payload_bytes']/1_000_000:.2f} MB |
| Config + payload | {rows['R']['config_plus_payload_bytes']/1_000_000:.2f} MB | {rows['A']['config_plus_payload_bytes']/1_000_000:.2f} MB | {rows['B']['config_plus_payload_bytes']/1_000_000:.2f} MB | {rows['C']['config_plus_payload_bytes']/1_000_000:.2f} MB |
| End-to-end simulation median | {rows['R']['simulation_wall_median_sec']:.2f} s | {rows['A']['simulation_wall_median_sec']:.2f} s | {rows['B']['simulation_wall_median_sec']:.2f} s | {rows['C']['simulation_wall_median_sec']:.2f} s |
| ROV lookup for 250k routes | {rows['R']['lookup_median_sec']:.2f} s | {rows['A']['lookup_median_sec']:.2f} s | {rows['B']['lookup_median_sec']:.2f} s | {rows['C']['lookup_median_sec']:.2f} s |
| Peak simulation RSS | {rows['R']['simulation_peak_rss_kb']/1024:.0f} MiB | {rows['A']['simulation_peak_rss_kb']/1024:.0f} MiB | {rows['B']['simulation_peak_rss_kb']/1024:.0f} MiB | {rows['C']['simulation_peak_rss_kb']/1024:.0f} MiB |

![Performance comparison](../../../docs/images/full-roa-performance.png)

## Validation Outcomes

| Result/action | ROA-only (R) | Models A/B/C |
|---|---:|---:|
| Valid | {int(baseline['state_valid']):,} | {int(prioritized['state_valid']):,} |
| Invalid | {int(baseline['state_invalid']):,} | {int(prioritized['state_invalid']):,} |
| NotFound | {int(baseline['state_not-found']):,} | {int(prioritized['state_not-found']):,} |
| Deny | {int(baseline['action_deny']):,} | {int(prioritized['action_deny']):,} |
| Deprefer | {int(baseline['action_deprefer']):,} | {int(prioritized['action_deprefer']):,} |
| Audit tag | {int(baseline['action_tag']):,} | {int(prioritized['action_tag']):,} |

![Validation outcomes](../../../docs/images/full-roa-validation-outcomes.png)

- A/B/C produced **identical state, decisive-priority, and route-action counts**.
- The supplemental inputs reduced NotFound by **{int(notfound_reduction):,} routes** ({notfound_reduction_pct:.1f}% of the ROA-only NotFound set; 3.89 percentage points of all routes).
- They added **8,764 Valid** and **959 Invalid** decisions. The additional Invalid decisions were not automatically treated alike: **142** triggered depreference and **817** triggered an audit tag, while the original **1,167** L1 Invalid decisions remained deny actions.

## Interpretation

1. **The framework changes policy expressiveness, not signed RPKI authority.** The L1 result remains decisive. Lower levels only act when higher levels are NotFound.
2. **The three deployment models are behaviorally equivalent in this test.** Live OpenBGPD tests and the scale assertion both produce the same actions for A/B/C.
3. **Costs move between components.** Model A keeps RTR and native ROV unchanged but creates a {rows['A']['config_bytes']/1_000_000:.2f} MB policy configuration. Model B keeps RTR unchanged and uses three sessions. Model C returns to one session but requires metadata support at both ends.
4. **Merged lookup avoids repeated table walks.** Model B's lookup median is {b_lookup_improvement:.1f}% lower than Model A's in this Python scale harness. B and C are nearly identical because they share the same post-ingestion representation.
5. **The added data volume matters when reading runtime.** A/B/C ingest {record_overhead:.1f}% more validation records than the ROA-only baseline. Their end-to-end overhead is therefore not a pure cost of the priority field.

`End-to-end simulation` includes input loading, index construction, and route validation. `ROV lookup` isolates validation of the 250,000 routes after loading and index construction.

## Boundaries

- The six-route tests are live OpenBGPD correctness tests; this 250,000-route benchmark is an offline replay of the same origin-validation semantics.
- It measures load, index construction, and validation lookup, not packet forwarding, convergence under churn, or production RTR synchronization.
- Model C reuses a reserved PDU byte only as a PoC. It is not a standards-compliant extension.
- The priority values and actions are an experiment profile. Operators may configure other mappings.
"""
    (RESULTS / "full-roa-analysis.md").write_text(text, encoding="utf-8")


def main() -> None:
    rows = load_rows()
    plot_performance(rows)
    plot_outcomes(rows)
    write_analysis(rows)
    print(json.dumps({"analysis": str(RESULTS / "full-roa-analysis.md"), "images": [str(IMAGES / "full-roa-performance.png"), str(IMAGES / "full-roa-validation-outcomes.png")]}, indent=2))


if __name__ == "__main__":
    main()
