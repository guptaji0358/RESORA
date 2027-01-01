# Detection Module: Test Analysis

## Purpose

Execute existing test suites, diagnose failures, identify critical coverage gaps, spot flaky/inconsistent tests, and propose or generate targeted regression tests for confirmed bugs.

## Responsibilities

- Run discovered unit, integration, and contract tests where safe and supported.
- Classify failing tests (real defect vs. stale test vs. environment blocker).
- Detect boundary-condition gaps and non-deterministic/flaky test behavior.

## Inputs

- Discovered test files and test runners from [`../core/technology-detection.md`](../core/technology-detection.md).

## Outputs

- Findings with `detection_method: test-analysis`, executed test summary (pass/fail/skip/error counts), and targeted regression test proposals.

## Dependencies

- [`../agents/detection-agent.md`](../agents/detection-agent.md)
- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/evidence-schema.md`](../protocols/evidence-schema.md)

## Execution Conditions

- Runs during `detection` when a test suite and compatible runner exist (or manual boundary review if no runner exists).

## Required Procedures

1. Execute existing tests using the repo's own configured runner (`pytest`, `npm test`, `cargo test`, `go test`, `dotnet test`, `mvn test`, etc.) with safe timeouts.
2. Parse actual results: exact counts of executed, passed, failed, skipped, and errored tests. Never fabricate counts.
3. For each failure, capture test name, command, assertion diff, and stack trace.
4. Identify missing coverage around `high_priority_paths`, error branches, and boundary values (0, negative, empty, max, null).
5. Flag flaky tests (order-dependent, wall-clock/sleep-dependent, unmocked network, shared mutable state).
6. During repair/verification, author targeted regression tests reproducing the confirmed root cause before/with the fix.

## Failure Handling

- **Missing Test Runner / Dependencies**: Do not auto-install; report missing tool and manual install hint in coverage report.
- **No Existing Tests**: Emit an `Informational`/`Low` (or `Medium` if core project) finding documenting missing automated test coverage.

## Completion Criteria

- Actual test run outcomes and counts recorded; all unrun tests documented with explicit reasons.
