# Protocol: Severity Schema

## Purpose

Establish consistent industry-standard severity levels, confidence categories, verification statuses, and uncalibrated numerical confidence guidance.

## Responsibilities

- Prevent severity inflation or deflation by tying levels to real impact, exploitability, and project context.
- Keep confidence strictly separate from verification state.
- Clarify that numerical confidence scores are heuristic unless formally calibrated.

## Inputs

- Technical details, impact analysis, exploitability, and affected scope of a finding.

## Outputs

- Assigned `severity`, `confidence_category`, `confidence_score`, and `verification_status` values.

## Dependencies

- [`finding-schema.md`](finding-schema.md)

## Execution Conditions

- Applied during Classification, Re-triaging, and Post-repair Verification.

## Required Procedures

### Severity Levels

- **Critical**: Immediate severe impact — remote/unauthenticated compromise, widespread data loss/corruption, hard production outage, exposed active secrets, or complete build failure blocking all work.
- **High**: Major functional breakage, serious security flaw with realistic preconditions, significant memory/resource leak in core paths, or failing core test suite/CI gate.
- **Medium**: Non-critical functional bug with workaround, moderate performance inefficiency, flaky tests, deprecated risky APIs, or unhandled edge cases.
- **Low**: Minor defect, localized edge-case inconsistency, minor maintainability hazard, or low-impact warning.
- **Informational**: Observation, technical debt, missing optional tooling, or hardening suggestion with no demonstrated defect.

### Confidence Levels (Separate from Verification)

- **Confirmed** (`0.95–1.00`): Directly demonstrated by deterministic execution, failing test, compiler error, or unambiguous language semantics.
- **High confidence** (`0.75–0.94`): Strong converging static/logic/dependency evidence with minimal assumptions.
- **Medium confidence** (`0.45–0.74`): Plausible defect supported by partial evidence; requires runtime or context confirmation.
- **Low confidence** (`0.10–0.44`): Heuristic suspicion or ambiguous pattern needing deeper investigation.

> **Calibration Notice**: Numerical `confidence_score` values are structured priority heuristics, **not** statistically calibrated probabilities, unless backed by an empirical calibration dataset.

### Verification Statuses (Separate from Confidence)

- `Confirmed`: Verified by direct unambiguous evidence.
- `Reproduced`: Deterministically triggered via repeatable steps/test.
- `Suspected`: Identified analytically; not yet reproduced.
- `Not reproducible`: Attempted reproduction failed under documented conditions.
- `Blocked`: Cannot verify due to missing tool, dependency, credential, or environment constraint.
- `Resolved`: Passed both Stage A and Stage B verification.
- `Regression detected`: Previously resolved or working behavior broke during repair/re-test.

## Failure Handling

- **Disputed Severity**: Record rationale and escalate to the Orchestrator; favor the higher severity only when impact evidence supports it.

## Completion Criteria

- Every finding carries explicit `severity`, `confidence_category`, uncalibrated `confidence_score`, and independent `verification_status` with zero conflation.
