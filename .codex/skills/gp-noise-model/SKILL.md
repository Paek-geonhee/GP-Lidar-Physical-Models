---
name: gp-noise-model
description: Use for Noise-only research, design, implementation, testing, or documentation; read the Noise plan and concept pair and do not modify Divergence or Intensity work.
---

# GP Noise Model

This skill scopes a task to the Noise worktree/branch.

- Read `Docs/PhysicalModels/noise/01_noise_research-plan.md` and `02_noise_core-concepts.md` before design or implementation.
- Treat Noise as one module with angular-ray, angular-hitpoint, and distance submodels.
- Keep native RGL noise, zero-noise, and sensor-specific CPU paths separate; preserve stable sensor/capture/ray/model seed inputs and `RGL_FIELD_RAY_IDX_U32` mapping.
- Limit changes to Noise implementation, its tests, and its two module documents. Do not change Divergence or Intensity code, plans, tests, or documents.
- Keep claims labeled by evidence status and update both module documents when the contract or acceptance criteria changes.
