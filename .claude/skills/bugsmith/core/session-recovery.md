# Core Module: Session Recovery

## Purpose

Enable safe, adaptive resumption of interrupted debugging sessions without repeating destructive operations, losing failure evidence, or overwriting unrelated user work.

## Responsibilities

- Detect existing session progress records in `<project_docs>/debug-state/progress/`.
- Validate integrity of saved stage records, checkpoints, Git HEAD, and modified file lists.
- Decide automatically whether recovery is safe (`auto_resume`) or ambiguous (`require_intervention`).
- Reconstruct pending stages and skip verified completed stages.

## Inputs

- Existing progress files from `<project_docs>/debug-state/progress/`.
- Current workspace Git state and file inventory.
- Checkpoint ledger from [`../repair/rollback.md`](../repair/rollback.md).

## Outputs

- Recovery decision (`auto_resume`, `rollback_then_resume`, or `require_intervention`).
- Recovery plan listing completed stages to reuse, stale stages to re-run, and conflicted files requiring human review.

## Dependencies

- [`../protocols/progress-schema.md`](../protocols/progress-schema.md)
- [`../repair/rollback.md`](../repair/rollback.md)
- [`../safety/data-preservation.md`](../safety/data-preservation.md)

## Execution Conditions

- Runs whenever prior session records exist or a workflow is explicitly invoked in `recovery-workflow` mode.

## Required Procedures

1. **Load & Validate Progress Records**
   - Parse every stage record; confirm required keys (`stage_id`, `status`, `timestamps`, `checkpoint_refs`, `output_refs`).
   - Verify referenced output files still exist and are readable.
2. **Reconcile Against Current Workspace**
   - Compare recorded `head_commit` and `modified_files` with current `git status` and `git rev-parse`.
   - Identify any changes made outside the debugging session after the last recorded timestamp.
3. **Classify Recovery Safety**
   - **Safe (`auto_resume`)**: Progress files valid, no conflicting external edits to workflow-owned files, completed checkpoints intact.
   - **Partial Rollback (`rollback_then_resume`)**: An interrupted `repair_execution` left unverified workflow-owned partial edits with a valid checkpoint.
   - **Ambiguous (`require_intervention`)**: Corrupted progress records, missing checkpoint refs, external edits overlapping workflow-owned repaired files, or Git history rewritten.
4. **Prevent Duplicate Destructive Actions**
   - Never re-apply an already-verified repair patch or re-run an already-rolled-back checkpoint blindly.
   - Always preserve original failure logs when resuming.

## Failure Handling

- **Corrupted JSON/Markdown State**: Preserve the corrupted file as `<name>.corrupt.<timestamp>`, stop autonomous mutations, and ask the user whether to start fresh or inspect manually.
- **Missing Checkpoint Reference**: Mark affected finding `blocked` and escalate rather than attempting unsafe rollback.

## Completion Criteria

- Explicit recovery decision recorded with supporting evidence.
- Resumed run starts cleanly at the earliest incomplete or invalidated stage with zero lost evidence.
