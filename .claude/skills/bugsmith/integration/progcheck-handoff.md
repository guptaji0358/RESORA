# Integration Module: Black-Box `/progcheck` Handoff

## Purpose

Provide a strict, privacy-preserving black-box integration boundary for handoff to the external `/progcheck` skill without inspecting, inventing, reproducing, or documenting its private implementation.

## Responsibilities

- Prepare structured, secret-free findings and handoff metadata from this framework.
- Detect whether a genuinely callable `/progcheck` interface exists in the current runtime.
- Invoke `/progcheck` **only** through a verified available interface.
- Capture returned outcomes when accessible; continue safe independent operations when unavailable.

## Inputs

- Validated findings store ([`../protocols/finding-schema.md`](../protocols/finding-schema.md)).
- Coverage report summary and strict project status.

## Outputs

- `handoff-bundle.json` (redacted structured payload).
- `integration-status` record: `invoked_and_confirmed` | `unavailable` | `invocation_failed` | `skipped`.
- Returned external output reference (only if genuinely returned).

## Dependencies

- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../safety/protected-files.md`](../safety/protected-files.md)

## Execution Conditions

- Optional handoff executed after `reporting` or `finalization` when requested or configured.

## Required Procedures

1. **Strict Privacy Rule**
   - **Never** request, inspect, read, copy, reverse-engineer, or document internal files, commands, schemas, or workflows of `/progcheck`.
   - Treat `/progcheck` solely as an opaque external dependency.
2. **Prepare Black-Box Handoff Package**
   - Include: `run_id`, `timestamp`, `project_status`, `findings` (schema-valid, redacted), `coverage_summary`, and `report_paths`.
3. **Probe Availability Without Peeking Inside**
   - Check only whether the host environment exposes an explicit callable command or skill invocation interface named `/progcheck`.
   - Do **not** scan or open private sibling directories to guess internals.
4. **Conditional Invocation**
   - If a verified interface exists: invoke it with the handoff bundle path/payload, capture actual exit/return status, and preserve raw errors on failure.
   - If unavailable: record `integration_status: unavailable`, preserve the prepared `handoff-bundle.json` for manual handoff, and continue independent completion cleanly.
5. **Honest Reporting**
   - Never claim `/progcheck` succeeded without actual confirmation from an invocation result.

## Failure Handling

- **Unavailable Interface**: Non-fatal; log limitation in the final report and coverage report.
- **Invocation Error**: Preserve error output (redacted), set `integration_status: invocation_failed`, and do not fake success.

## Completion Criteria

- Redacted handoff bundle exists, privacy boundary was 100% preserved, and integration status accurately reflects observed runtime facts.
