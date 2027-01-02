# Repair Module: Repair Planning

## Purpose

Design prioritized, minimal, low-risk, checkpointed repair plans with explicit verification criteria before any source file is modified.

## Responsibilities

- Prioritize findings by severity, dependencies, blast radius, affected functionality, security impact, and repair risk.
- Choose the optimal adaptive repair strategy per finding.
- Require checkpoint creation and verification planning before execution.

## Inputs

- Consolidated findings with completed root-cause analysis.
- Dependency graph between findings and repository components.

## Outputs

- Ordered `repair-plan.json` (or structured Markdown plan) specifying per-finding strategy, target files, risk level, checkpoint plan, and verification tests.

## Dependencies

- [`root-cause-analysis.md`](root-cause-analysis.md)
- [`rollback.md`](rollback.md)
- [`../protocols/severity-schema.md`](../protocols/severity-schema.md)

## Execution Conditions

- Runs during `repair_planning` after reporting and before `repair_execution`.

## Required Procedures

### Mandatory 8-Step Pre-Edit Checklist

1. Confirm the finding's current status and eligibility for repair.
2. Review/complete root-cause analysis.
3. Identify all affected components and files.
4. Examine finding and module dependencies (fix foundational defects first).
5. Select adaptive repair strategy:
   - `direct_correction` (single localized defect)
   - `root_cause_correction` (origin fix resolving symptom/group)
   - `multi_location_correction` (synchronized update across callers/contracts)
   - `justified_refactor` (only when minimal patch cannot cleanly fix the root cause; must state justification)
   - `dependency_correction` (manifest/lock constraint fix; report manual install steps if needed)
   - `configuration_correction` (non-protected config fix)
6. Estimate regression risk (`low`, `medium`, `high`) and blast radius.
7. Schedule an individual or batch checkpoint via [`rollback.md`](rollback.md).
8. Define exact Stage A & Stage B verification plan (tests, build check, repro check).

### Prioritization Order

Rank by: (1) foundational dependency order, (2) `Critical`/`High` security & correctness severity, (3) blast radius / core functionality, (4) repair risk (lower risk first among ties).

## Failure Handling

- **Touches Protected File or Dirty User File**: Exclude from autonomous batch, flag `requires_user_action`, and document rationale.

## Completion Criteria

- Every planned repair has all 8 checklist items complete, exclusive file assignment, checkpoint strategy, and verification plan.
