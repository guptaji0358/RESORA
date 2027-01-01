# Repair Module: Isolated Repair

## Purpose

Isolate concurrent or risky repairs using Git branches or worktrees where genuinely supported, preventing multiple agents from overwriting the same files or corrupting the user's working tree.

## Responsibilities

- Detect whether Git worktrees/branches are supported and safe in the current environment.
- Assign exclusive file ownership locks when running parallel repairs.
- Validate diffs, detect conflicts, check dependencies, and preserve user modifications before integrating any change.

## Inputs

- Approved repair plan and Git capability status from [`../core/project-discovery.md`](../core/project-discovery.md).

## Outputs

- Isolated branch/worktree reference (when supported) or sequential locked workspace execution record, plus inspected integration diff.

## Dependencies

- [`rollback.md`](rollback.md)
- [`../agents/conflict-resolution.md`](../agents/conflict-resolution.md)
- [`../safety/data-preservation.md`](../safety/data-preservation.md)

## Execution Conditions

- Active during `repair_execution`.

## Required Procedures

1. **Probe Isolation Support**: Never assume Git worktrees work; verify `is_repo: true`, clean enough state, and `git worktree` availability.
2. **Select Isolation Mode**:
   - **Worktree/Branch Mode**: Create a dedicated debug branch/worktree (`debug/<run_id>/<finding_id>`) per independent repair task.
   - **Sequential Locked Mode**: When worktrees are unavailable (or repo is not Git), run repairs strictly one at a time on locked file scopes with pre-edit backup checkpoints.
3. **Pre-Integration Gate**:
   - Inspect `git diff` completely.
   - Confirm zero conflict markers and zero edits to unrelated/user-owned files.
   - Re-verify dependencies between integrated fixes.
4. **Clean Up**: Remove temporary worktrees cleanly only after integration or verified rollback.

## Failure Handling

- **Worktree Creation Fails**: Fall back cleanly to Sequential Locked Mode and record the limitation.
- **Integration Conflict**: Route immediately to [`../agents/conflict-resolution.md`](../agents/conflict-resolution.md).

## Completion Criteria

- Zero concurrent unisolated writes to any file; integrated diffs reviewed and free of unintended user-file changes.
