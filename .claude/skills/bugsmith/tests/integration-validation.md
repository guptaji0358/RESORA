# Validation Suite: Integration & Interface Validation

## Purpose

Verify that agent contracts, finding schemas, evidence schemas, progress records, checkpoint formats, and the black-box `/progcheck` boundary agree across modules without contradictions or privacy leaks.

## Responsibilities

- Validate canonical field consistency across `protocols/`, `agents/`, `repair/`, `verification/`, `templates/`, and `integration/`.
- Confirm `/progcheck` remains strictly black-box with zero invented internal commands/schemas.
- Confirm safety boundaries prohibit destructive global resets and automatic package installation.

## Inputs

- All Markdown modules in `bugsmith/`.

## Outputs

- Interface validation checks emitted by [`validate_skill.py`](validate_skill.py) plus manual cross-file audit findings.

## Dependencies

- [`validate_skill.py`](validate_skill.py)
- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/progress-schema.md`](../protocols/progress-schema.md)
- [`../integration/progcheck-handoff.md`](../integration/progcheck-handoff.md)

## Execution Conditions

- Run alongside structural validation before release.

## Required Procedures

1. Confirm all 23 finding schema fields exist in `protocols/finding-schema.md`.
2. Confirm all 8 canonical workflow stage IDs match between `core/workflow-controller.md` and `protocols/progress-schema.md`.
3. Confirm confidence categories and verification statuses remain separate and distinct.
4. Confirm strict completion statuses (`REPAIR_COMPLETE`, `PROJECT_HEALTHY`, `INCOMPLETE`) match across `SKILL.md`, `verification/completion-criteria.md`, and `templates/final-report.md`.
5. Confirm `integration/progcheck-handoff.md` explicitly forbids inspecting/inventing `/progcheck` internals.
6. Confirm prohibited destructive commands (`git reset --hard`, `git clean -fd`) appear **only** inside explicit prohibition/safety rules.

## Failure Handling

- Any schema drift or contradiction must be resolved in the authoritative protocol module first, then synced across referencing modules.

## Completion Criteria

- Zero schema, contract, privacy, or safety-rule contradictions detected.
