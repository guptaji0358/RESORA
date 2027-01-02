# Workflow: Session Recovery

## Purpose

Safely inspect, reconcile, and resume (or halt for user intervention) an interrupted debugging session using saved stage progress records and checkpoints.

## Responsibilities

- Prevent repeating completed destructive operations, losing original failure logs, or overwriting subsequent user changes.

## Inputs

- Saved `<report_root>/debug-state/progress/*.json` records and checkpoint ledger.

## Outputs

- Recovery assessment, updated stage states, and resumed execution or clear user escalation message.

## Dependencies

- [`../core/session-recovery.md`](../core/session-recovery.md)
- [`../repair/rollback.md`](../repair/rollback.md)
- [`../safety/data-preservation.md`](../safety/data-preservation.md)

## Execution Conditions

- Invoked automatically when prior unfinished session state is detected, or explicitly requested by the user.

## Required Procedures

1. Execute [`../core/session-recovery.md`](../core/session-recovery.md) state validation and workspace reconciliation.
2. If `auto_resume`: resume cleanly at the earliest incomplete stage, keeping completed outputs intact.
3. If `rollback_then_resume`: execute scoped rollback of the interrupted partial repair via [`../repair/rollback.md`](../repair/rollback.md), verify user baseline intact, then re-plan/resume.
4. If `require_intervention`: stop without modifying files; report exact corrupted/conflicted paths and present clear next-step options.

## Failure Handling

- Never delete original progress logs or failure evidence; archive corrupted files with timestamps.

## Completion Criteria

- Session either cleanly resumes to terminal completion or stops safely with zero data loss and actionable escalation details.
