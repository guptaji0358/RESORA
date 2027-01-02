# Detection Module: Dynamic Analysis

## Purpose

Safely execute application components in an authorized local environment to observe runtime behavior, exceptions, input handling, execution paths, and state-related defects.

## Responsibilities

- Verify safe execution conditions before running any project code.
- Observe runtime crashes, unhandled exceptions, unexpected outputs, and invalid state transitions.
- Capture reproducible runtime evidence without mutating external/production systems.

## Inputs

- Project inventory, detected entry points, and `TaskEnvelope`.

## Outputs

- Findings with `detection_method: dynamic-analysis`, sanitized commands/exit codes/stack traces, and coverage delta.

## Dependencies

- [`../agents/detection-agent.md`](../agents/detection-agent.md)
- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/evidence-schema.md`](../protocols/evidence-schema.md)
- [`../safety/workspace-boundaries.md`](../safety/workspace-boundaries.md)
- [`../safety/protected-files.md`](../safety/protected-files.md)

## Execution Conditions

- Runs only when safe local execution is possible without touching production databases, external paid APIs, or protected credentials.

## Required Procedures

1. **Safety Gate**: Confirm no destructive side effects (DB drops, live emails, external writes, production endpoints).
2. **Execute Isolated Components**: Run safe CLI modes, dry-run flags, local mock servers, or targeted reproduction scripts with timeouts.
3. **Inspect Behavior**:
   - Unhandled exceptions and crashes.
   - Unexpected exit codes and error swallowing.
   - Invalid/edge input handling (empty, null, oversized, malformed, Unicode).
   - State corruption, stale cache, or ordering anomalies.
4. **Clean Up**: Stop spawned background processes and remove temporary workflow scratch files.

## Failure Handling

- **Requires External Secrets / Live Network / Prod Access**: Do not ask for pasted secrets; mark dynamic analysis `blocked` for those components and record exact limitation.
- **Process Hang**: Kill cleanly after timeout, capture evidence, and report potential deadlock/blocking defect.

## Completion Criteria

- Safe runtime paths exercised with captured exit codes/outputs; all unexecutable paths documented with reasons.
