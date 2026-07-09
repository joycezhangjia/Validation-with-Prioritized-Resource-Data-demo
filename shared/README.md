# Shared Test Inputs and Results

Use this directory for data and scripts shared by Model A/B/C experiments.

Suggested subdirectories:

- `routes/`: synthetic BGP updates and optional real RIB samples.
- `validation-data/`: authoritative RPKI VRPs and supplemental/local data.
- `conflict-matrix/`: nine-case priority-safe truth table tests.
- `scripts/`: replay, validation, and reporting scripts.
- `results/`: generated summaries, counters, logs, and figures.

Priority-safe conflict matrix:

| Authoritative RPKI | Supplemental Data | Expected Action |
| --- | --- | --- |
| Valid | Valid | accept |
| Valid | Invalid | accept + log conflict |
| Valid | NotFound | accept |
| Invalid | Valid | reject/drop; block lower-priority override |
| Invalid | Invalid | reject/drop |
| Invalid | NotFound | reject/drop |
| NotFound | Valid | accept/monitor |
| NotFound | Invalid | deprefer/warn/monitor |
| NotFound | NotFound | normal policy |
