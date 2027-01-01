# Agent Module: Conflict Resolution

## Purpose

Detect and resolve conflicting file modifications, duplicate findings, or contradictory verification conclusions produced by multiple agents.

## Responsibilities

- Prevent simultaneous independent edits to the same files.
- Resolve overlapping diffs before integrating isolated branches/worktrees.
- Reconcile contradictory severity, root-cause, or verification assessments using evidence precedence.

## Inputs

- Pending diffs/branches from Repair Agents.
- Findings with overlapping fingerprints or contradictory `verification_status`.

## Outputs

- Merged conflict-free change set (or explicit escalation) and reconciled finding records.

## Dependencies

- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/severity-schema.md`](../protocols/severity-schema.md)
- [`../repair/isolated-repair.md`](../repair/isolated-repair.md)
- [`../repair/rollback.md`](../repair/rollback.md)

## Execution Conditions

- Runs whenever parallel repair branches converge, two findings collide, or Stage A and Stage B disagree.

## Required Procedures

1. **File Modification Conflicts**
   - Inspect unified diffs before merging.
   - If two changes touch unrelated regions cleanly, merge and re-run affected tests.
   - If changes overlap semantically or syntactically, do **not** blind-merge: revert the lower-priority patch to its checkpoint and re-plan sequentially on top of the higher-priority verified fix.
2. **Finding & Classification Conflicts**
   - Evidence precedence: deterministic runtime/build/test output > static control-flow proof > heuristic analysis.
   - Keep both raw evidence entries linked even after choosing the canonical status.
3. **Verification Disagreement (Stage A vs. Stage B)**
   - Stage B (`Independent Verification Agent`) holds veto authority over declaring a finding `Resolved`.
   - Record both Stage A and Stage B assessments; return failing fixes to [`../repair/retry-strategy.md`](../repair/retry-strategy.md).

## Failure Handling

- **Unresolvable Merge Conflict**: Abort merge cleanly without losing user changes, restore checkpointed state, and escalate with exact file/line diff summary.

## Completion Criteria

- Zero unresolved merge markers exist in the workspace.
- Every finding conflict has a documented evidence-based resolution.
