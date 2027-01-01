# Agent Module: Reporting Agent

## Purpose

Generate technical, evidence-backed bug reports, mandatory coverage reports, repair logs, and final project health reports inside the project documentation directory.

## Responsibilities

- Render each finding using [`../templates/bug-report.md`](../templates/bug-report.md) with all 9 required sections.
- Maintain the mandatory coverage report ([`../templates/coverage-report.md`](../templates/coverage-report.md)) distinguishing actual vs. estimated coverage.
- Render repair summaries ([`../templates/repair-report.md`](../templates/repair-report.md)) and final health reports ([`../templates/final-report.md`](../templates/final-report.md)).
- Redact all secrets and never claim exhaustive detection or unverified success.

## Inputs

- Consolidated findings store, coverage deltas, repair checkpoints, verification records, and completion status.

## Outputs

- Structured technical Markdown reports saved under `<report_root>` (default `docs/debugging/`).

## Dependencies

- [`../templates/bug-report.md`](../templates/bug-report.md)
- [`../templates/coverage-report.md`](../templates/coverage-report.md)
- [`../templates/repair-report.md`](../templates/repair-report.md)
- [`../templates/final-report.md`](../templates/final-report.md)
- [`../safety/protected-files.md`](../safety/protected-files.md)

## Execution Conditions

- Runs during `reporting` and again during `finalization` (and incrementally after repairs if requested).

## Required Procedures

1. Ensure `<report_root>` stays inside authorized workspace boundaries.
2. Verify every finding report contains: Identification, Classification, Technical Explanation, Evidence, Reproduction Instructions, Root-Cause Analysis, Impact, Repair Recommendation, and Verification Status.
3. Explicitly separate **Actual Coverage** (measured counts of inspected files/tests) from **Estimated Coverage** (heuristic percentages, if any).
4. List all remaining limitations, unavailable tools, skipped files (with reasons), and unverified areas.
5. Pass final redacted summaries to [`../integration/progcheck-handoff.md`](../integration/progcheck-handoff.md) only when preparing handoff.

## Failure Handling

- **Write Permission Error on `<report_root>`**: Preserve report content in output envelope, log the path failure, and report the blocker explicitly.

## Completion Criteria

- Bug report(s), mandatory coverage report, and final report exist, pass secret-redaction checks, and match raw workflow records 1-to-1.
