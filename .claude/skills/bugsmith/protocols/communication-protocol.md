# Protocol: Communication Protocol

## Purpose

Standardize structured data + natural-language messaging between the Orchestrator, logical specialist agents, adapters, and the user.

## Responsibilities

- Define task request and agent result envelopes so outputs remain machine-parseable and human-readable.
- Ensure secret-free communication across all handoffs and logs.
- Support both parallel and sequential delegation modes identically.

## Inputs

- Orchestrator task directives and agent execution outputs.

## Outputs

- Validated `TaskEnvelope` and `ResultEnvelope` payloads paired with concise natural-language rationale.

## Dependencies

- [`finding-schema.md`](finding-schema.md)
- [`evidence-schema.md`](evidence-schema.md)
- [`../safety/protected-files.md`](../safety/protected-files.md)

## Execution Conditions

- Applies to every delegation, handoff, retry, conflict report, and verification submission.

## Required Procedures

### Task Envelope (Orchestrator -> Agent)

- `task_id`: Unique ID (e.g., `TSK-001`).
- `run_id`: Session run ID.
- `stage_id`: Current stage name.
- `role`: Target logical agent role from `agent-registry.md`.
- `objective`: Concise natural-language goal.
- `scope_paths`: Authorized relative file/dir paths (read-only or read-write flagged).
- `required_modules`: Relative skill module paths to load for this task.
- `inputs`: Referenced IDs/paths (never pasted secrets).
- `constraints`: Timeouts, safety flags, retry attempt number.
- `expected_outputs`: Required schema/artifact outputs.

### Result Envelope (Agent -> Orchestrator)

- `task_id`, `role`, `status` (`completed` | `partial` | `blocked` | `failed`).
- `summary`: Concise natural-language findings/outcome.
- `artifacts_written`: Relative paths created or modified.
- `findings`: Array of finding objects (or IDs referencing saved files).
- `evidence_refs`: IDs of attached evidence entries.
- `coverage_delta`: Files inspected, skipped (with reason), tools run, tools missing.
- `errors`: Non-empty list if partial/blocked/failed.
- `checkpoint_ref`: Checkpoint ID if files were modified.

## Failure Handling

- **Malformed Envelope**: Request structured correction once; if still malformed, treat task as `failed` and record raw redacted summary.
- **Secret Leak in Message**: Immediately redact before persisting or forwarding downstream.

## Completion Criteria

- All inter-agent messages include both structured fields and a concise natural-language summary without raw secrets.
