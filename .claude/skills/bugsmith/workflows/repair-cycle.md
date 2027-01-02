# Workflow: Targeted Repair Cycle

## Purpose

Repair, verify, and document a previously discovered set of findings without re-running full repository detection from scratch.

## Responsibilities

- Re-confirm target findings against current workspace state, plan minimal repairs, execute inside checkpoints, and run two-stage verification.

## Inputs

- Existing finding IDs/records (conforming to [`../protocols/finding-schema.md`](../protocols/finding-schema.md)) and authorized workspace path.

## Outputs

- Checkpoints, minimal diffs, Stage A & B verification records, repair report, and updated final status.

## Dependencies

- [`../repair/repair-planning.md`](../repair/repair-planning.md)
- [`../repair/isolated-repair.md`](../repair/isolated-repair.md)
- [`../repair/retry-strategy.md`](../repair/retry-strategy.md)
- [`../repair/rollback.md`](../repair/rollback.md)
- [`../verification/independent-review.md`](../verification/independent-review.md)

## Execution Conditions

- Selected when valid existing findings are supplied or loaded from an earlier `detection-only` session.

## Required Procedures

1. Validate existing findings against current Git HEAD and `user_owned_baseline` (quick targeted discovery check).
2. Run `repair_planning` (8-step checklist + priority ordering).
3. Execute `repair_execution` with individual/batch checkpoints and Stage A checks.
4. Execute `verification` (independent Stage B review + regression validation).
5. On failure, invoke retry/rollback rules.
6. Run `finalization` to update bug reports, emit repair report, and compute strict completion status.

## Failure Handling

- Stale finding (code moved or already fixed): Re-verify before editing; mark `Resolved` or `Not reproducible` honestly.

## Completion Criteria

- Every targeted finding is either `verified_resolved` (Stage A + B passed), `escalated`, or `blocked` with preserved evidence.
