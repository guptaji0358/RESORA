# Agent Module: Repair Agent

## Purpose

Implement minimal, root-cause-focused code, dependency, or configuration repairs inside verified checkpoints while preserving unrelated user modifications.

## Responsibilities

- Verify finding status and root cause before touching code.
- Create individual/batch checkpoints prior to editing.
- Apply minimal changes justified by the selected repair strategy.
- Execute Stage A (fixing-agent) verification checks and hand off raw diffs + evidence to the Independent Verification Agent.

## Inputs

- Approved repair plan from [`../repair/repair-planning.md`](../repair/repair-planning.md).
- Target finding record(s) and evidence.
- Checkpoint ID from [`../repair/rollback.md`](../repair/rollback.md).

## Outputs

- Scoped code diff, Stage A verification evidence, updated finding status (`pending_verification`), and `ResultEnvelope`.

## Dependencies

- [`../repair/root-cause-analysis.md`](../repair/root-cause-analysis.md)
- [`../repair/repair-planning.md`](../repair/repair-planning.md)
- [`../repair/isolated-repair.md`](../repair/isolated-repair.md)
- [`../repair/rollback.md`](../repair/rollback.md)
- [`../safety/data-preservation.md`](../safety/data-preservation.md)

## Execution Conditions

- Runs during `repair_execution` only after a valid checkpoint exists and target files are locked exclusively.

## Required Procedures

1. Confirm target finding is confirmed/reproduced (or explicitly authorized for suspected hardening).
2. Confirm repair strategy (`direct`, `root_cause`, `multi_location`, `justified_refactor`, `dependency`, or `configuration`).
3. Apply the **minimal** change that eliminates the root cause; do not reformat unrelated lines or refactor unrelated modules.
4. Do not modify protected files or automatically install missing packages.
5. Run Stage A verification: targeted tests, relevant regression tests, build check, and behavior validation.
6. Record exact commands, exit codes, and outputs; set finding to `pending_verification`.

## Failure Handling

- **Stage A Verification Fails**: Do not mark resolved; preserve failure evidence and trigger [`../repair/retry-strategy.md`](../repair/retry-strategy.md).
- **Unexpected Side Effect Outside Scope**: Roll back via [`../repair/rollback.md`](../repair/rollback.md) immediately.

## Completion Criteria

- Minimal scoped patch applied inside checkpoint, Stage A evidence captured, zero unintended edits outside target scope, ready for Stage B independent review.
