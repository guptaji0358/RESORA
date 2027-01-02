# Workflow: Complete Autonomous Audit & Repair

## Purpose

Execute the end-to-end defect management pipeline: `Discover -> Analyze -> Detect -> Classify -> Report -> Delegate -> Repair -> Verify -> Document`.

## Responsibilities

- Orchestrate all 8 canonical stages sequentially/adaptively from discovery through strict finalization.

## Inputs

- Authorized workspace path and user request.

## Outputs

- Inventory, findings store, bug reports, coverage report, checkpoints, repair report, final report, and optional `/progcheck` handoff bundle.

## Dependencies

- [`../core/orchestrator.md`](../core/orchestrator.md)
- [`../core/workflow-controller.md`](../core/workflow-controller.md)
- [`../verification/completion-criteria.md`](../verification/completion-criteria.md)

## Execution Conditions

- Default workflow when user asks for full debugging, audit, and autonomous repair.

## Required Procedures

1. `discovery`: Run project discovery, tech detection, Git baseline, and agent capability probe.
2. `detection`: Run all applicable `detection/*.md` methodologies across the full repo with priority on changed/untracked files.
3. `classification`: Validate against `finding-schema.md`, assign severity/confidence/verification separately, fingerprint duplicates, group root causes.
4. `reporting`: Generate technical bug reports and mandatory coverage report in `<report_root>`.
5. `repair_planning`: Prioritize eligible findings, complete 8-step checklist, create checkpoint plan.
6. `repair_execution`: Create checkpoints, isolate edits, apply minimal root-cause fixes, run Stage A verification.
7. `verification`: Run independent Stage B verification and regression validation; retry/rollback on failure.
8. `finalization`: Compute strict status (`REPAIR_COMPLETE` / `PROJECT_HEALTHY` / `INCOMPLETE`), write repair & final reports, attempt black-box `/progcheck` handoff if available.

## Failure Handling

- Halt and invoke [`recovery-workflow.md`](recovery-workflow.md) on unexpected interruption; preserve all evidence and checkpoints.

## Completion Criteria

- All 8 stages reach terminal states with complete progress records and final report.
