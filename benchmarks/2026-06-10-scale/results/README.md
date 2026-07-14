# Scale Benchmark Results

Data date: 2026-06-10.

AFI: IPv4 only.

Scale points: 1000, 10000, 50000, 100000, 250000.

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
