---
name: gp-intensity-model
description: Use for Intensity-only research, design, implementation, testing, or documentation; read the Intensity plan and concept pair and do not modify Noise or Divergence work.
---

# GP Intensity Model

This skill scopes a task to the Intensity worktree/branch.

- Read `Docs/PhysicalModels/intensity/01_intensity_research-plan.md` and `02_intensity_core-concepts.md` before design or implementation.
- Keep `DefaultIntensity`, native/entity intensity, reflectivity, and any future attenuation as separate inputs and decisions; do not silently introduce an attenuation model.
- Preserve finite intensity values, hit/ray metadata, existing PointCloud2 fields, frame/topic/point-count contracts, and Game Thread snapshot versus worker-copy boundaries.
- Limit changes to Intensity implementation, its tests, and its two module documents. Do not change Noise or Divergence code, plans, tests, or documents.
- Keep zero/native/CPU baselines separate and update both module documents when the contract or acceptance criteria changes.
