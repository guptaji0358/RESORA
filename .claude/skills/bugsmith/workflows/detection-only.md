# Workflow: Detection-Only Audit

## Purpose

Perform comprehensive read-only discovery, detection, classification, deduplication, and technical reporting without modifying any source code.

## Responsibilities

- Guarantee zero source mutations while delivering maximum feasible detection depth and mandatory coverage reporting.

## Inputs

- Authorized workspace path and user request.

## Outputs

- Inventory, deduplicated findings store, technical bug reports, coverage report, final report, and optional `/progcheck` handoff bundle.

## Dependencies

- [`../core/orchestrator.md`](../core/orchestrator.md)
- [`../agents/detection-agent.md`](../agents/detection-agent.md)
- [`../agents/reporting-agent.md`](../agents/reporting-agent.md)

## Execution Conditions

- Selected when user requests inspection, audit, review, or bug hunting without autonomous edits.

## Required Procedures

1. Run `discovery`, `detection`, `classification`, and `reporting`.
2. Mark `repair_planning`, `repair_execution`, and `verification` as `skipped_with_reason` (`mode=detection-only`).
3. Run `finalization` to compute honest status (e.g., `INCOMPLETE` if unresolved critical/high bugs or missing tools exist) and emit final report.

## Failure Handling

- Unavailable tools are recorded honestly in coverage; no packages installed automatically.

## Completion Criteria

- Zero project source files modified; complete bug and coverage reports written under `<report_root>`.
