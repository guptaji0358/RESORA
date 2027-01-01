# Agent Module: Delegation Protocol

## Purpose

Govern how the Orchestrator dispatches tasks, isolates file ownership, enforces timeouts, collects structured results, and handles agent failures.

## Responsibilities

- Wrap every assignment in a `TaskEnvelope` per [`../protocols/communication-protocol.md`](../protocols/communication-protocol.md).
- Enforce exclusive file write locks during parallel repairs.
- Validate returned `ResultEnvelope` payloads before advancing the workflow.

## Inputs

- Execution plan and `agent-assignment-table`.
- `TaskEnvelope` payloads.

## Outputs

- Validated `ResultEnvelope` records integrated into stage progress and finding stores.

## Dependencies

- [`agent-registry.md`](agent-registry.md)
- [`conflict-resolution.md`](conflict-resolution.md)
- [`../protocols/communication-protocol.md`](../protocols/communication-protocol.md)

## Execution Conditions

- Invoked on every Orchestrator-to-agent dispatch.

## Required Procedures

1. **Pre-Flight Check**
   - Verify adapter is available and target paths pass [`../safety/workspace-boundaries.md`](../safety/workspace-boundaries.md).
   - For write tasks, confirm no other active task owns the same file path(s).
2. **Dispatch**
   - Send `TaskEnvelope` with only the modules required for that task (adaptive loading).
   - Record task start in the stage progress record.
3. **Result Collection & Validation**
   - Require explicit `status`, `summary`, `artifacts_written`, `findings`/`evidence_refs`, and `coverage_delta`.
   - Never assume silence means success.
4. **Handoff Integrity**
   - Check that every finding cited matches [`../protocols/finding-schema.md`](../protocols/finding-schema.md).
   - Hand off overlapping modifications to [`conflict-resolution.md`](conflict-resolution.md).

## Failure Handling

- **Agent Timeout / Crash**: Mark task `failed`, preserve partial redacted logs, release file locks, and retry once with a reduced scope or fallback adapter.
- **Repeated Failure**: Record blocker in stage progress and escalate to the Orchestrator.

## Completion Criteria

- All dispatched tasks reach terminal status with locks released and results validated.
