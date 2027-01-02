# Verification Module: Test Strategy

## Purpose

Define adaptive verification testing tailored to each defect type, risk level, and available test infrastructure.

## Responsibilities

- Select the smallest sufficient verification suite covering targeted reproduction, regression checks, and build integrity.
- Guide targeted regression test authoring when existing tests do not cover the repaired root cause.
- Distinguish executed tests from skipped or unavailable checks.

## Inputs

- Repaired finding(s), risk estimates, and test framework metadata.

## Outputs

- Per-finding verification test plan and actual execution results (command, exit code, pass/fail/skip counts).

## Dependencies

- [`../detection/test-analysis.md`](../detection/test-analysis.md)
- [`../protocols/evidence-schema.md`](../protocols/evidence-schema.md)

## Execution Conditions

- Runs during Stage A (Repair Agent) and re-checked/expanded during Stage B (Independent Verification Agent).

## Required Procedures

1. **Targeted Reproduction Test**: Confirm the original failing scenario now passes.
2. **Relevant Regression Suite**: Run tests covering modified files, callers, and adjacent components (expand to full suite when blast radius is high or suite is fast).
3. **Build & Type Check**: Run compilation/type checks where applicable.
4. **Boundary & Negative Cases**: Verify empty, null, boundary, and error-path inputs tied to the defect.
5. Record exact commands, exit codes, and counts. Never mark an unrun test as passed.

## Failure Handling

- **No Test Runner Available**: Perform manual behavioral verification where safe; mark automated test gap explicitly so strict completion status reflects it accurately.

## Completion Criteria

- Verification evidence clearly documents every executed, skipped, and unavailable check.
