---
name: gp-experiment-reference
description: Use when defining, running, analyzing, or documenting physical-model accuracy and performance experiments; consult only Docs/EXPERIMENT_PROTOCOL.md for fixed conditions and verdicts.
---

# GP Experiment Reference

Use this skill for A/B conditions, statistical validation, benchmark execution, and result reporting.

- Read only `Docs/EXPERIMENT_PROTOCOL.md` as the normative experiment reference.
- Keep warm-up, repetitions, hardware/software identifiers, raw-data paths, and execution IDs intact.
- Distinguish graph submission time from completed GPU work and native publisher completion from subscriber receipt.
- Keep `zero`, common native, and sensor-specific CPU paths separate for each physical module.
- Do not overwrite raw runs or report a performance/accuracy verdict when the protocol document is missing. State the missing path and label any interim run `[계획]` or `[보류]`.
- Module-specific experiment design must also cite the module's research-plan and core-concepts documents.
