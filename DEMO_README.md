# Prioritized Validation Demo

This workspace separates the demo into three implementation tracks that correspond to the draft deployment models.

- `models/model-a-no-rtr-change`: no RTR protocol change; use existing OpenBGPD validation and policy mechanisms as much as possible.
- `models/model-b-session-priority`: no RTR payload change; add router-side session/input priority and priority-aware merge behavior.
- `models/model-c-rtr-metadata`: explicit RTR metadata/tagging extension; protocol-extension proof of concept only.
- `shared`: shared test cases, route inputs, validation data, scripts, and result summaries.

Recommended implementation order:

1. Model A: demonstrate priority-safe behavior with minimal or no router change.
2. Priority-safe conflict matrix under `shared` and Model A/B outputs.
3. Model B: prototype router-side priority-aware merge and compare with Model A.
4. Operational counters/logging.
5. Model C only as optional future/protocol-extension PoC.
