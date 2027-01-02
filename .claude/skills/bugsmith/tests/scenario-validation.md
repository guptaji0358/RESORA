# Validation Suite: Scenario Walkthrough Matrix

## Purpose

Document end-to-end verification of the 12 mandatory operational scenarios against the skill modules, clearly distinguishing what is verified structurally/programmatically versus what is verified via conceptual protocol walkthrough.

## Responsibilities

- Trace each scenario through exact responsible modules, state transitions, checkpoints, and expected terminal statuses.
- Never claim a live multi-agent runtime test passed when only a structural check or walkthrough was executed.

## Inputs

- Complete `bugsmith/` module set.

## Outputs

- Honest verification matrix covering all 12 scenarios.

## Dependencies

- [`../core/workflow-controller.md`](../core/workflow-controller.md)
- [`../repair/retry-strategy.md`](../repair/retry-strategy.md)
- [`../repair/rollback.md`](../repair/rollback.md)
- [`../verification/completion-criteria.md`](../verification/completion-criteria.md)

## Execution Conditions

- Run during QA audit prior to delivery.

## Required Procedures

Trace and confirm each scenario maps cleanly to explicit, contradiction-free instructions:

| # | Scenario | Responsible Modules | Expected Behavior / Terminal Status | Verification Basis |
| --- | --- | --- | --- | --- |
| 1 | Successful full debugging | `workflows/complete-audit.md`, `core/orchestrator.md`, `verification/independent-review.md` | All 8 stages completed; Stage A + Stage B pass; `REPAIR_COMPLETE: true`, `PROJECT_HEALTHY: true` only if health checks pass | Protocol walkthrough |
| 2 | Multiple independent defects | `repair/repair-planning.md`, `repair/isolated-repair.md`, `agents/delegation-protocol.md` | Prioritized by severity/dependencies/risk; isolated branches or locked sequential runs | Protocol walkthrough |
| 3 | Duplicate findings | `protocols/finding-schema.md`, `core/orchestrator.md` | Fingerprinting marks `duplicate` + root-cause grouping creates `RCG-*`; all occurrences preserved | Schema + walkthrough |
| 4 | Unreproducible findings | `protocols/severity-schema.md`, `repair/root-cause-analysis.md` | Kept as `Not reproducible` / `Suspected`; never patched blindly or falsely resolved | Protocol walkthrough |
| 5 | Missing dependencies | `core/technology-detection.md`, `detection/dependency-analysis.md` | Zero auto-install; logged in `tools_unavailable` with manual install hints; status `INCOMPLETE` if blocking | Protocol walkthrough |
| 6 | Agent failure | `agents/delegation-protocol.md`, `integration/agent-adapters/sequential-single-agent.md` | Locks released, partial logs saved, fallback adapter invoked | Protocol walkthrough |
| 7 | Conflicting agent modifications | `agents/conflict-resolution.md`, `repair/isolated-repair.md` | Diff inspected; no blind merge; lower-priority patch reverted and re-planned sequentially | Protocol walkthrough |
| 8 | Failed repair | `repair/retry-strategy.md`, `verification/independent-review.md` | Attempt evidence preserved; strategy switched; capped at `max_attempts`; escalated if unresolved | Protocol walkthrough |
| 9 | Rollback | `repair/rollback.md`, `safety/data-preservation.md` | Only workflow-owned files restored; pre-existing user changes & untracked files untouched | Protocol walkthrough |
| 10 | Interrupted workflow & recovery | `core/session-recovery.md`, `workflows/recovery-workflow.md`, `protocols/progress-schema.md` | Valid state -> `auto_resume`; partial repair -> `rollback_then_resume`; corrupt/ambiguous -> `require_intervention` | Protocol walkthrough |
| 11 | Unavailable `/progcheck` | `integration/progcheck-handoff.md` | Black-box handoff bundle saved; `integration_status: unavailable`; workflow finishes independently | Protocol walkthrough |
| 12 | Cross-platform constraints | `integration/agent-adapters/adapter-contract.md`, `safety/workspace-boundaries.md`, `core/project-discovery.md` | POSIX-relative schemas, OS-native command probes, Windows/Linux/macOS quoting | Protocol walkthrough |

## Failure Handling

- Any scenario lacking a clear module handoff or terminal status is a spec defect and must be patched immediately.

## Completion Criteria

- All 12 scenarios trace cleanly through real modules with zero dead ends, ambiguous states, or overstated test claims.
