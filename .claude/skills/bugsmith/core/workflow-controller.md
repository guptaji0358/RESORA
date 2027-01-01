# Core Module: Workflow Controller

## Purpose

Enforce legal state transitions, stage ordering, dependency gates, checkpoint requirements, and strict completion gating across all debugging workflows.

## Responsibilities

- Maintain the canonical stage state machine (`pending -> in_progress -> completed | blocked | failed | skipped_with_reason`).
- Enforce prerequisite gates before starting downstream stages.
- Manage retry counters and escalation triggers in coordination with [`../repair/retry-strategy.md`](../repair/retry-strategy.md).
- Trigger adaptive module loading per stage so unused specialist files are not loaded prematurely.
- Record every stage transition in persistent progress records.

## Inputs

- Selected workflow definition (`workflows/*.md`).
- Current stage progress records ([`../protocols/progress-schema.md`](../protocols/progress-schema.md)).
- Execution outcomes from active agents.

## Outputs

- Validated stage transitions and updated progress records.
- Next-action directive (`advance`, `retry`, `fallback`, `escalate`, `complete`, or `halt_for_user`).

## Dependencies

- [`../protocols/progress-schema.md`](../protocols/progress-schema.md)
- [`../verification/completion-criteria.md`](../verification/completion-criteria.md)
- [`session-recovery.md`](session-recovery.md)

## Execution Conditions

- Active during every stage transition across all workflows.

## Required Procedures

1. **Canonical Stage Sequence**
   - `discovery` -> `detection` -> `classification` -> `reporting` -> `repair_planning` -> `repair_execution` -> `verification` -> `finalization`.
   - `detection-only` terminates after `reporting` + `finalization` (skipping repair stages with explicit reason `mode=detection-only`).
2. **Enforce Stage Gates**
   - `detection` requires completed `discovery`.
   - `classification` requires at least one detection result or documented skip/failure for every planned method.
   - `repair_execution` requires a completed `repair_planning` entry **and** a recorded checkpoint reference.
   - `verification` requires both Stage A (fixing-agent) and Stage B (independent review) records for repaired findings.
   - `finalization` requires coverage report completion and strict status computation.
3. **Adaptive Transition Control**
   - On `failed`, check if failure is transient/environment-related or retryable within configured limit (`default_max_repair_attempts: 3`).
   - On `blocked`, never silently convert to `completed`; propagate blocker into final completion status (`INCOMPLETE` when critical/blocking).
4. **Update Persistent Records**
   - Write timestamped state transitions after each stage starts and ends.

## Failure Handling

- **Invalid Transition Attempt** (e.g., jumping from `detection` to `verification`): Reject the transition, log an internal protocol error, and keep the previous valid state.
- **Unreadable Progress State**: Pause workflow mutation and delegate to [`session-recovery.md`](session-recovery.md).

## Completion Criteria

- Every transition in the run log follows the legal state machine.
- No stage is marked `completed` without its required output artifacts existing and passing schema checks.
