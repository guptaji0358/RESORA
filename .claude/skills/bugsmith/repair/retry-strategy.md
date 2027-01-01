# Repair Module: Intelligent Retry & Escalation

## Purpose

Handle failed repairs adaptively without infinite loops or lost evidence — diagnosing why verification failed, switching strategies, reassigning agents when helpful, and escalating cleanly at the attempt limit.

## Responsibilities

- Capture and preserve original failure evidence from every failed attempt.
- Classify failure origin (`fix_defect`, `environment_issue`, `pre_existing_unrelated`, or `incomplete_root_cause`).
- Select a different strategy on retry rather than repeating the exact same broken edit.
- Enforce a hard configurable retry cap (`default_max_attempts: 3`).

## Inputs

- Failed Stage A or Stage B verification evidence and current repair checkpoint.

## Outputs

- Retry directive (`retry_new_strategy`, `reassign_agent`, `rollback_and_pause`, or `escalate_unresolved`) with preserved attempt history.

## Dependencies

- [`rollback.md`](rollback.md)
- [`../protocols/evidence-schema.md`](../protocols/evidence-schema.md)
- [`../core/workflow-controller.md`](../core/workflow-controller.md)

## Execution Conditions

- Invoked whenever Stage A or Stage B verification fails for a repair attempt.

## Required Procedures

1. **Preserve Failure Evidence**: Save raw logs/diffs under attempt-numbered names (`<finding_id>.attempt-<n>.log`); never overwrite attempt 1 when running attempt 2.
2. **Classify Failure Cause**:
   - `fix_defect`: Patch broke tests/build or failed to fix root cause -> re-analyze root cause, switch strategy (e.g., `direct_correction` -> `root_cause_correction` or `multi_location_correction`).
   - `environment_issue`: Missing runtime/tool/network -> stop retrying code edits, mark `Blocked`.
   - `pre_existing_unrelated`: Failure already existed in baseline -> document separately; do not keep mutating valid fix.
3. **Roll Back Failed Patch** (if it worsened state) via [`rollback.md`](rollback.md) before trying a new strategy.
4. **Delegate Alternately** when helpful (e.g., run Logic Analysis pass before next Repair attempt).
5. **Enforce Retry Cap**: After `max_attempts` (default `3`), stop autonomously editing that finding, mark `lifecycle_status: escalated`, restore last clean checkpoint, and document all attempts clearly.

## Failure Handling

- **Unbounded Loop Risk**: Hard-stop immediately when `attempt >= max_attempts`.

## Completion Criteria

- Finding either passes both verification stages within attempt limit or is cleanly rolled back and escalated with full preserved attempt history.
