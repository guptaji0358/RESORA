# Safety Module: Data Preservation

## Purpose

Guarantee that autonomous debugging, repair, verification, and rollback preserve all pre-existing user changes, untracked files, unrelated branches, and original failure evidence.

## Responsibilities

- Capture the pre-workflow user baseline (`modified_files`, `staged_files`, `untracked_files`).
- Prohibit destructive global VCS/filesystem commands (`git reset --hard`, `git clean -fd`, `rm -rf` on user dirs).
- Preserve original failure evidence across retries and rollbacks.
- Distinguish workflow-owned files from user-owned files.

## Inputs

- Git status baseline from [`../core/project-discovery.md`](../core/project-discovery.md).
- Workflow-owned file list and checkpoint ledger.

## Outputs

- Ownership classification (`user_owned` vs. `workflow_owned`) and preservation verification checks.

## Dependencies

- [`workspace-boundaries.md`](workspace-boundaries.md)
- [`protected-files.md`](protected-files.md)

## Execution Conditions

- Active before any write, repair, branch switch, test cleanup, or rollback operation.

## Required Procedures

1. **Snapshot User Baseline**
   - Record every file modified, staged, or untracked before the workflow makes its first edit.
2. **Never Blindly Reset**
   - Prohibited commands: `git reset --hard`, `git checkout -- .`, `git restore .`, `git clean -fd` (unless explicitly scoped to newly created workflow-only temp files).
3. **Overlap Guard**
   - If a finding requires modifying a file already in `user_owned` dirty state:
     - Prefer creating an isolated patch/stash or Git worktree if supported;
     - Otherwise stop autonomous mutation on that file and request user confirmation or commit/stash guidance.
4. **Preserve Evidence Permanently**
   - Append retry/failure artifacts with attempt suffixes (`attempt-1`, `attempt-2`) rather than overwriting prior logs.

## Failure Handling

- **Unsafe Preservation State**: Halt modification immediately, keep existing files intact, and report which files prevented safe autonomous execution.

## Completion Criteria

- At workflow completion or rollback, every pre-existing user modification and untracked file remains intact and unmodified.
