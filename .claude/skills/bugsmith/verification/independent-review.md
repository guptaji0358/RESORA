# Verification Module: Two-Stage Independent Review

## Purpose

Enforce strict two-stage verification — Stage A (Fixing Agent) followed by Stage B (Independent Verification Agent) — so no repair is marked `Resolved` purely on the fixing agent's self-assessment.

## Responsibilities

- Record Stage A and Stage B evaluations independently.
- Validate root-cause fix completeness, scope minimalism, regression-test adequacy, and evidence integrity.
- Grant Stage B explicit veto authority over resolution claims.

## Inputs

- Original finding record, reproduction steps, raw `git diff`, and Stage A results.

## Outputs

- Dual-stage verification record (`stage_a`, `stage_b`, `final_verification_status`).

## Dependencies

- [`../agents/verification-agent.md`](../agents/verification-agent.md)
- [`test-strategy.md`](test-strategy.md)
- [`regression-validation.md`](regression-validation.md)

## Execution Conditions

- Mandatory for every finding transitioned to `pending_verification`.

## Required Procedures

### Stage A — Fixing-Agent Verification

The Repair Agent executes and records:
- Targeted tests / reproduction confirmation.
- Relevant regression tests.
- Build/type checks.
- Behavior validation summary.

### Stage B — Independent Verification

A different agent (or isolated fresh review pass in `sequential-single-agent` fallback, honestly labeled) independently checks:
1. Original defect & reproduction steps — was the **root cause** genuinely eliminated?
2. Raw diff — are changes minimal and free of unintended edits, debug leftovers, or secrets?
3. Regression tests — do they actually fail before the fix (or meaningfully test the bug) and pass after?
4. Evidence — do raw tool outputs and exit codes support resolution?

Stage B must **not** rubber-stamp Stage A's summary. Record both Stage A and Stage B results verbatim in the finding and repair reports.

## Failure Handling

- **Stage B Rejects or Finds Gap**: Keep finding unresolved (`Regression detected` or `Blocked`), attach Stage B critique, and trigger retry or rollback.

## Completion Criteria

- Every repaired finding has both Stage A and Stage B outcomes documented with supporting evidence.
