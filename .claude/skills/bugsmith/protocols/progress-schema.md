# Protocol: Progress Schema

## Purpose

Define persistent, per-stage progress records enabling reliable tracking, auditing, coverage aggregation, and safe session recovery.

## Responsibilities

- Store separate progress records for each stage rather than a single opaque log.
- Record inputs, outputs, timestamps, assigned agents, processed findings, errors, checkpoints, and recovery metadata.

## Inputs

- Stage transitions from [`../core/workflow-controller.md`](../core/workflow-controller.md).
- Agent result envelopes from [`communication-protocol.md`](communication-protocol.md).

## Outputs

- Per-stage files stored at `<project_docs>/debug-state/progress/<stage_id>.json` (or `.md` if JSON tooling unavailable).

## Dependencies

- [`../core/workflow-controller.md`](../core/workflow-controller.md)
- [`../repair/rollback.md`](../repair/rollback.md)

## Execution Conditions

- Created at stage start, updated at major milestones/retries, and sealed at stage completion.

## Required Procedures

### Required Stage IDs

`discovery`, `detection`, `classification`, `reporting`, `repair_planning`, `repair_execution`, `verification`, `finalization`

### Required Fields Per Stage Record

- `run_id`: Unique debugging session identifier.
- `stage_id`: One of the 8 canonical stage IDs.
- `status`: `pending` | `in_progress` | `completed` | `blocked` | `failed` | `skipped_with_reason`.
- `input_refs`: List of input files, IDs, or prior stage IDs.
- `output_refs`: List of artifacts written by this stage.
- `started_at`: ISO-8601 UTC timestamp (or `null` if pending).
- `completed_at`: ISO-8601 UTC timestamp (or `null` if unfinished).
- `agent_assignments`: List of `{role, adapter, task_id, status}`.
- `findings_processed`: List of finding IDs created, updated, repaired, or verified.
- `errors`: List of `{timestamp, code, message, recoverable}`.
- `checkpoint_refs`: List of checkpoint IDs associated with this stage.
- `recovery_info`: `{resumable: bool, last_safe_step: string, baseline_head: string, notes: string}`.

## Failure Handling

- **Atomic Write Protection**: Write to a temp file and rename/replace to avoid truncated progress files on crash or interruption.
- **Timestamp Skew**: Record UTC timestamps consistently across Windows, Linux, and macOS.

## Completion Criteria

- All stages for the executed workflow have valid, complete, non-truncated progress records.
