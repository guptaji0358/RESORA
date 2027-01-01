# Verification Module: Regression Validation

## Purpose

Verify that applied repairs do not break existing functionality, introduce new defects, alter unintended behavior, or degrade performance/security in neighboring components.

## Responsibilities

- Compare pre-repair and post-repair test/build baselines.
- Flag any newly failing test, new static/type warning, or changed behavior outside repair scope.
- Set finding status to `Regression detected` when regressions occur.

## Inputs

- Pre-repair baseline test/build results from Detection.
- Post-repair diff and executed verification results.

## Outputs

- Regression comparison summary (`no_regression` | `regression_detected` | `partial_check`) with exact diffs.

## Dependencies

- [`test-strategy.md`](test-strategy.md)
- [`../protocols/severity-schema.md`](../protocols/severity-schema.md)

## Execution Conditions

- Runs after each repair batch and prior to finalization.

## Required Procedures

1. Diff test outcomes (newly failing, newly passing, newly skipped).
2. Re-run relevant static/type/build checks on modified files and dependents.
3. Inspect `git diff` for unintended contract/signature/serialization/error-message changes.
4. Confirm previously passing tests remain passing.

## Failure Handling

- **New Failure Detected**: Mark finding `Regression detected`, preserve failure output, and route to [`../repair/retry-strategy.md`](../repair/retry-strategy.md).

## Completion Criteria

- Baseline vs. post-repair comparison recorded with zero hidden regressions.
