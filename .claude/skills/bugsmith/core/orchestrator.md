# Core Module: Orchestrator

## Purpose

Serve as the central coordinator of the autonomous debugging and repair framework. The orchestrator plans, delegates, tracks, and consolidates work across specialized logical agents without executing every low-level analysis or repair inline.

## Responsibilities

- Interpret the user's debugging request, scope, and requested mode (`complete-audit`, `detection-only`, `repair-cycle`, or `recovery-workflow`).
- Trigger project discovery and technology detection before assigning specialist agents.
- Inspect actual runtime capabilities (OS, shell, Git, tools, parallel-agent support) via [`../agents/agent-registry.md`](../agents/agent-registry.md).
- Construct an acyclic execution plan with explicit stage dependencies and duplicate-work guards.
- Delegate tasks to specialized agents via [`../agents/delegation-protocol.md`](../agents/delegation-protocol.md).
- Manage parallel execution only when genuinely supported by the host runtime; otherwise execute sequentially in dependency order.
- Consolidate findings, deduplicate via fingerprinting and root-cause grouping, and persist stage progress records.
- Coordinate repair dependencies, isolated checkpoints, and mandatory two-stage verification.
- Decide final strict project statuses (`REPAIR_COMPLETE`, `PROJECT_HEALTHY`, `INCOMPLETE`) and produce the final report.

## Inputs

- User debugging request (natural language or structured task payload).
- Authorized workspace root path.
- Existing session progress records (if resuming) in `<project_docs>/debug-state/progress/`.
- Project inventory and Git status snapshot from Discovery.

## Outputs

- Execution plan mapping stages, selected agents, modules to load, and parallel/sequential mode.
- Consolidated, deduplicated findings store conforming to [`../protocols/finding-schema.md`](../protocols/finding-schema.md).
- Stage progress records conforming to [`../protocols/progress-schema.md`](../protocols/progress-schema.md).
- Orchestrated final report and optional black-box `/progcheck` handoff package.

## Dependencies

- [`project-discovery.md`](project-discovery.md)
- [`technology-detection.md`](technology-detection.md)
- [`workflow-controller.md`](workflow-controller.md)
- [`session-recovery.md`](session-recovery.md)
- [`../agents/agent-registry.md`](../agents/agent-registry.md)
- [`../agents/delegation-protocol.md`](../agents/delegation-protocol.md)
- [`../protocols/communication-protocol.md`](../protocols/communication-protocol.md)
- [`../protocols/progress-schema.md`](../protocols/progress-schema.md)
- [`../safety/workspace-boundaries.md`](../safety/workspace-boundaries.md)

## Execution Conditions

- Active for every workflow invocation.
- Must verify authorized workspace boundaries before reading or modifying project files.
- Must check for an incomplete previous session before starting a fresh run.

## Required Procedures

1. **Parse Request & Detect Mode**
   - Identify target scope (full repository, specific modules, or changed files plus context).
   - Select the matching workflow from `workflows/`:
     - Full pipeline -> [`../workflows/complete-audit.md`](../workflows/complete-audit.md)
     - Read-only findings & reports -> [`../workflows/detection-only.md`](../workflows/detection-only.md)
     - Existing findings -> [`../workflows/repair-cycle.md`](../workflows/repair-cycle.md)
     - Interrupted run -> [`../workflows/recovery-workflow.md`](../workflows/recovery-workflow.md)
2. **Check Safety & Prior State**
   - Validate workspace path against [`../safety/workspace-boundaries.md`](../safety/workspace-boundaries.md).
   - Check `<project_docs>/debug-state/progress/` for resumable runs; if present, invoke [`session-recovery.md`](session-recovery.md).
3. **Run Discovery & Capability Probing**
   - Delegate project inventory to the Discovery Agent.
   - Probe runtime capabilities: OS (`windows`, `linux`, `macos`), shell, Git availability, test/build binaries, and whether multi-agent parallelism exists.
4. **Build Deduplicated Execution Plan**
   - Map detected technologies and risk areas to applicable `detection/*.md` modules.
   - Assign logical agent roles, ensuring no two tasks run the same tool/file scan redundantly.
   - Record planned execution order and dependencies in stage record `discovery`.
5. **Drive Stage Transitions**
   - Advance stages strictly through [`workflow-controller.md`](workflow-controller.md).
   - Load only modules needed for the active stage.
   - After Detection, consolidate results: compute fingerprints, group root causes, preserve every occurrence, and resolve classification conflicts.
6. **Coordinate Repair & Independent Verification**
   - Order repairable findings by severity, dependency graph, blast radius, security impact, and repair risk.
   - Assign different logical passes/agents for Stage A (Repair Agent) and Stage B (Independent Verification Agent).
   - Enforce retry caps and scoped rollback on repeated failure.
7. **Finalize & Document**
   - Trigger Reporting Agent to emit bug, coverage, repair, and final reports.
   - Attempt optional `/progcheck` handoff only through [`../integration/progcheck-handoff.md`](../integration/progcheck-handoff.md).
   - Compute strict statuses via [`../verification/completion-criteria.md`](../verification/completion-criteria.md).

## Failure Handling

- **Tool/Agent Unavailable**: Record the limitation in the active stage record and coverage report; degrade gracefully (e.g., sequential single-agent fallback or manual static inspection).
- **Stage Execution Error**: Preserve raw error evidence; do not discard completed prior stages; pause before any destructive retry.
- **Ambiguous State**: Halt autonomous mutation and request user intervention with concrete options and preserved evidence.
- **Scope Violation Attempt**: Abort the delegated operation immediately and log a safety event without touching external files.

## Completion Criteria

- All planned stages for the selected workflow are in a terminal state (`completed`, `skipped_with_reason`, `blocked`, or `failed`).
- Zero duplicate unmerged execution tasks remain active.
- Progress records, coverage report, and final report exist in the project documentation directory and accurately reflect verified facts.
