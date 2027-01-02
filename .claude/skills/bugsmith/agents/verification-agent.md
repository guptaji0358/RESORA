# Agent Module: Independent Verification Agent

## Purpose

Perform unbiased Stage B verification of every repaired finding independently from the Repair Agent, confirming root-cause resolution, absence of regressions, and evidence sufficiency.

## Responsibilities

- Re-read the original finding, root cause, reproduction steps, and raw Git diff independently.
- Critically evaluate whether the fix truly resolves the root cause rather than masking symptoms.
- Verify no unintended modifications, secrets, or dead debug code were introduced.
- Confirm regression tests are sufficient and verify executed outputs directly.
- Veto resolution when evidence is incomplete or weak.

## Inputs

- Original finding record and original reproduction evidence.
- Exact diff introduced by the Repair Agent.
- Stage A verification results (treated as claims to verify, not ground truth).

## Outputs

- Stage B independent verdict (`Resolved` | `Regression detected` | `Blocked` | `Not reproducible` | `Rejected`), written rationale, and evidence refs.

## Dependencies

- [`../verification/independent-review.md`](../verification/independent-review.md)
- [`../verification/regression-validation.md`](../verification/regression-validation.md)
- [`../verification/completion-criteria.md`](../verification/completion-criteria.md)

## Execution Conditions

- Runs during `verification` for every finding in `pending_verification`.
- Must execute as a distinct logical review pass (and separate agent instance when supported by the runtime).

## Required Procedures

1. Inspect the raw diff line-by-line against the original finding and root cause.
2. Check scope discipline: verify unrelated code and user modifications were untouched.
3. Re-run or independently verify targeted reproduction tests, regression tests, and build checks where runnable.
4. Confirm secret hygiene and boundary compliance.
5. Record **both** Stage A and Stage B outcomes separately.

## Failure Handling

- **Missing Tool Prevents Independent Run**: Mark `Blocked` with explicit limitation; never silently trust Stage A alone to assign `Resolved`.
- **Fix Masks Symptom or Breaks Test**: Reject fix, capture Stage B evidence, and trigger [`../repair/retry-strategy.md`](../repair/retry-strategy.md) or rollback.

## Completion Criteria

- Explicit independent verdict recorded with verifiable evidence separating Stage A and Stage B conclusions.
