# Repair Module: Scoped Checkpoints & Rollback

## Purpose

Implement safe individual and batch checkpoints with tightly scoped rollback that reverts **only** workflow-owned changes while preserving all pre-existing user modifications, untracked files, and unrelated work.

## Responsibilities

- Record checkpoints before every individual repair or batch of repairs.
- Execute surgical rollbacks limited strictly to checkpointed workflow-owned files/commits.
- Refuse unsafe rollback rather than risking user data loss.

## Inputs

- Git HEAD/baseline state, target file list, finding IDs, and assigned repair agent.

## Outputs

- Checkpoint ledger entry stored in `<report_root>/debug-state/checkpoints/<checkpoint_id>.json` and rollback verification evidence.

## Dependencies

- [`../safety/data-preservation.md`](../safety/data-preservation.md)
- [`../protocols/progress-schema.md`](../protocols/progress-schema.md)

## Execution Conditions

- Checkpoint creation is mandatory prior to every `repair_execution` edit.
- Rollback executes on failed unrecoverable repairs, conflicting edits, or interrupted partial edits.

## Required Procedures

### Checkpoint Schema (Individual & Batch)

- `checkpoint_id`: e.g., `CHK-0001` (individual) or `CHK-BATCH-0001` (batch).
- `scope`: `individual` | `batch`.
- `git_ref`: Base commit SHA / branch ref / patch-backup reference (or `non_git_backup`).
- `backup_refs`: Paths to pre-edit file snapshots inside `<report_root>/debug-state/backups/<checkpoint_id>/` (used when Git is absent or files are dirty).
- `modified_files`: Exact list of workflow-owned files covered by this checkpoint.
- `finding_ids`: Associated finding IDs.
- `repair_agent`: Logical role + adapter.
- `timestamp`: ISO-8601 UTC.
- `verification_state`: `pending` | `stage_a_passed` | `verified_resolved` | `failed` | `rolled_back`.

### Safe Rollback Procedure

1. Verify every file in `modified_files` has not received conflicting external user edits after the checkpoint timestamp.
2. Restore **only** the listed `modified_files` from `git_ref` (if cleanly committed/tracked) or from `backup_refs`.
3. **Never** run `git reset --hard`, `git checkout -- .`, `git restore .`, or `git clean -fd`.
4. Confirm via `git status` / checksums that `user_owned_baseline` files remain identical.
5. Update checkpoint `verification_state: rolled_back` (keep record permanently; never delete history).

## Failure Handling

- **Unsafe Rollback Detected** (missing backup, overlapping external edit, or rewritten Git history): Stop immediately, do **not** run destructive commands, and report exact affected files to the user.

## Completion Criteria

- Checkpoint exists before edits; after any rollback, only workflow-owned files were reverted and user baseline integrity is verified.
