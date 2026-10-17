---
name: gp-divergence-model
description: Use for Divergence-only research, design, implementation, testing, or documentation; read the Divergence plan and concept pair and do not modify Noise or Intensity work.
---

# GP Divergence Model

This skill scopes a task to the Divergence worktree/branch.

- Read `Docs/PhysicalModels/divergence/01_divergence_research-plan.md` and `02_divergence_core-concepts.md` before design or implementation.
- Generate real scene intersection candidates; never synthesize hidden returns by copying one hit.
- Preserve stable sensor/original-ray/capture/sample metadata and use `RGL_FIELD_RAY_IDX_U32` after compact; candidate grouping and return selection must remain explicit.
- Limit changes to Divergence implementation, its tests, and its two module documents. Do not change Noise or Intensity code, plans, tests, or documents.
- Keep representative-ray, supplemental-ray, native baseline, and measured results distinct; update both module documents when the contract or acceptance criteria changes.
