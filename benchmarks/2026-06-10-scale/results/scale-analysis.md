# 2026-06-10 Scale Benchmark Analysis
## Scope
- Source data: 72 `/mnt/demo/multi_source_data/2026-06-10`, read-only.
- Benchmark host: 67 `/home/zj/prioritized-validation/demo/benchmarks/2026-06-10-scale`.
- AFI: IPv4 only in this first scale benchmark.
- Scale points: 1000, 10000, 50000, 100000, 250000 routes and per-level validation objects.
- Models use the same route sample and the same L1/L2/L3 validation samples.

## Key Findings
- At 250,000 routes, Model A generated a 15.39 MB OpenBGPD config, while Model B/C configs stayed below 1 KB.
- Model A config parsing increased to 1.019s and 39.0 MB RSS; Model B/C remained around 0.003s/0.004s.
- Validation simulation time was similar across models at 250,000 routes: A 14.00s, B 13.91s, C 13.95s. This indicates the deployment model mainly changes input/config handling, not the core priority-safe validation cost.
- Model B and C carry all three validation levels through RTR-like inputs (14.24 MB); Model A carries only L1 via RTR (4.77 MB) and shifts L2/L3 into router policy/config.

## Summary Table

| Size | Model | Config | Config parse | RTR-like payload | Validation time | Result states |
| ---: | :---: | ---: | ---: | ---: | ---: | --- |
| 1,000 | A | 0.06 MB | 0.009s | 0.02 MB | 0.05s | V=2, I=0, N=998 |
| 1,000 | B | 0.00 MB | 0.004s | 0.06 MB | 0.05s | V=2, I=0, N=998 |
| 1,000 | C | 0.00 MB | 0.004s | 0.06 MB | 0.05s | V=2, I=0, N=998 |
| 10,000 | A | 0.62 MB | 0.044s | 0.19 MB | 0.50s | V=192, I=6, N=9802 |
| 10,000 | B | 0.00 MB | 0.003s | 0.57 MB | 0.50s | V=192, I=6, N=9802 |
| 10,000 | C | 0.00 MB | 0.004s | 0.57 MB | 0.50s | V=192, I=6, N=9802 |
| 50,000 | A | 3.09 MB | 0.201s | 0.95 MB | 2.67s | V=4898, I=242, N=44860 |
| 50,000 | B | 0.00 MB | 0.004s | 2.86 MB | 2.69s | V=4898, I=242, N=44860 |
| 50,000 | C | 0.00 MB | 0.003s | 2.86 MB | 2.61s | V=4898, I=242, N=44860 |
| 100,000 | A | 6.17 MB | 0.395s | 1.91 MB | 5.49s | V=19026, I=1422, N=79552 |
| 100,000 | B | 0.00 MB | 0.004s | 5.71 MB | 5.48s | V=19026, I=1422, N=79552 |
| 100,000 | C | 0.00 MB | 0.004s | 5.71 MB | 5.48s | V=19026, I=1422, N=79552 |
| 250,000 | A | 15.39 MB | 1.019s | 4.77 MB | 14.00s | V=95569, I=4701, N=149730 |
| 250,000 | B | 0.00 MB | 0.003s | 14.24 MB | 13.91s | V=95569, I=4701, N=149730 |
| 250,000 | C | 0.00 MB | 0.004s | 14.24 MB | 13.95s | V=95569, I=4701, N=149730 |

## Interpretation
- Model A is attractive for deployment because it avoids protocol/router-core changes, but large L2/L3 inputs make router configuration grow linearly.
- Model B keeps RTR payload unchanged and avoids config growth, but requires router implementation changes to preserve decisive priority in validation/filter/show paths.
- Model C has similar runtime validation behavior to Model B, but moves priority into RTR metadata; this improves per-object expressiveness at the cost of protocol compatibility work.
- The six-route live demos should be used to show behavior; this benchmark should be used to discuss scaling trade-offs.
