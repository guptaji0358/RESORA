# Agent Module: Detection Agent

## Purpose

Provide the unified execution contract shared by all specialized detection roles (Static, Dynamic, Test, Logic, Dependency, Security, Performance, and Build analysis).

## Responsibilities

- Execute assigned `detection/*.md` methodologies across the full project with extra depth on `high_priority_paths`.
- Emit normalized finding records and adaptive secret-free evidence.
- Report exact actual coverage (`files_inspected`, `files_skipped`, `reasons`, `tools_run`, `tools_unavailable`).

## Inputs

- `TaskEnvelope` naming the assigned `detection/*.md` module(s), project inventory, and tech stack.

## Outputs

- Normalized findings array, evidence entries, and `coverage_delta` inside `ResultEnvelope`.

## Dependencies

- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/evidence-schema.md`](../protocols/evidence-schema.md)
- [`../protocols/severity-schema.md`](../protocols/severity-schema.md)
- [`../safety/protected-files.md`](../safety/protected-files.md)

## Execution Conditions

- Runs during the `detection` stage. Read-only by default (only Test/Dynamic/Build agents may run non-destructive local commands).

## Required Procedures

1. Load only the assigned `detection/*.md` module(s).
2. Inspect `high_priority_paths` first, then sweep remaining project components.
3. Do not duplicate work already assigned to another detection role.
4. Capture concrete evidence before creating a finding; mark uncertain items honestly as `Suspected`.
5. Track every skipped file and unavailable tool honestly.

## Failure Handling

- **Missing Tool**: Do not install automatically; record tool name, purpose, and manual installation command in `coverage_delta.tools_unavailable`, and perform best-effort manual inspection where safe.
- **Runtime Crash During Safe Execution**: Capture stack trace/exit code as evidence and stop repeating crashing inputs.

## Completion Criteria

- `ResultEnvelope` includes schema-valid findings, redacted evidence, and exact actual coverage metrics.
