---
name: gp-implementation-reference
description: Use when designing or implementing sensor physical-model code; consult only Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md for data, coordinate, thread, and lifecycle contracts.
---

# GP Implementation Reference

Use this skill before changing module or sensor code.

- Read only `Docs/SENSOR_MODEL_IMPLEMENTATION_PLAN.md` for the normative data, coordinate, thread, ownership, metadata, and lifecycle contract.
- Reconcile it with actual source only to identify drift; do not silently rewrite the contract from source behavior.
- Keep UObject access and pose/config snapshots on the Game Thread and pass copied values to workers.
- Preserve `FRGLCoordinateConverter`, capture metadata, `RGL_FIELD_RAY_IDX_U32`, and process-global Scene lifecycle rules.
- If the document is missing, mark the design as blocked or provisional and do not invent a replacement contract in code.
- Design and implementation for Noise, Divergence, or Intensity must also cite that module's `01_*_research-plan.md` and `02_*_core-concepts.md` pair.
