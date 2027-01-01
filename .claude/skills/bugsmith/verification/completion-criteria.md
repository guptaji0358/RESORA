# Verification Module: Strict Completion Criteria

## Purpose

Define non-negotiable, honest project completion statuses separating workflow completion from overall project health.

## Responsibilities

- Compute `REPAIR_COMPLETE`, `PROJECT_HEALTHY`, and `INCOMPLETE` strictly from verified evidence.
- Prevent claiming a healthy project merely because the workflow finished running.

## Inputs

- Final consolidated findings store, coverage report, test/build results, and verification records.

## Outputs

- Explicit status object containing `repair_status`, `health_status`, `overall_status`, and itemized justification.

## Dependencies

- [`independent-review.md`](independent-review.md)
- [`../protocols/severity-schema.md`](../protocols/severity-schema.md)

## Execution Conditions

- Mandatory during `finalization` before emitting the final report.

## Required Procedures

### Strict Status Definitions

1. **`REPAIR_COMPLETE`**
   - True **only** when **all** verified repairable findings have passed both Stage A and Stage B verification (`Resolved`).
   - Does **not** automatically imply `PROJECT_HEALTHY`.
2. **`PROJECT_HEALTHY`**
   - True **only** when:
     - Defined project health checks (relevant tests + build) passed with actual evidence;
     - Zero unresolved `Critical` or `High` severity defects remain;
     - Zero outstanding blocking validation failures remain;
     - No critical coverage gaps prevent trusting the result.
3. **`INCOMPLETE`**
   - Must be assigned whenever **any** of the following hold:
     - Verified bugs remain unresolved or escalated.
     - Important tests cannot run.
     - Required tools are unavailable (blocking verification/detection).
     - Verification is blocked.
     - Critical coverage gaps remain.

### Combined Reporting Rule

Always emit both booleans/statuses explicitly (e.g., `REPAIR_COMPLETE: true | PROJECT_HEALTHY: false | OVERALL: INCOMPLETE — 2 critical tests blocked by missing runner`).

## Failure Handling

- **Ambiguous Evidence**: Default conservatively to `INCOMPLETE` and state the exact missing evidence required to clear the blocker.

## Completion Criteria

- Final status matches raw finding/coverage/verification records with zero optimistic rounding.
