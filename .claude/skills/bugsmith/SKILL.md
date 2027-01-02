---
name: bugsmith
description: Modular, multi-agent skill system for autonomous software debugging, defect detection, root-cause analysis, minimal repair, independent verification, rollback, and documentation.
---

# Autonomous Debugging & Repair Framework

An agent-orchestrated, adaptive, cross-platform skill system for complete software defect management:

`Discover -> Analyze -> Detect -> Classify -> Report -> Delegate -> Repair -> Verify -> Document`

## Identity & Scope

- **Name**: `bugsmith`
- **Architecture**: Layered, orchestrator-led multi-agent system with adaptive module loading.
- **Operating Mode**: Autonomous within explicit workspace and safety boundaries.
- **Cross-Platform Target**: Windows (PowerShell/CMD), Linux (POSIX sh/bash), macOS (zsh/bash).
- **Version Control**: Git (branches/worktrees when supported; scoped checkpoints always).
- **Privacy Boundary**: External `/progcheck` integration is strictly black-box.

## Activation Conditions

Activate this skill when the user asks to:

- Audit, debug, or inspect a repository or changed files for defects.
- Reproduce, classify, and root-cause bugs across code, tests, builds, dependencies, security, or performance.
- Perform autonomous or semi-autonomous minimal repairs with verification and rollback support.
- Resume an interrupted debugging session from saved stage progress records.
- Generate structured technical bug reports, coverage reports, repair logs, or final health verdicts.

Do **not** activate for trivial single-line syntax questions, conceptual-only explanations, or tasks outside authorized workspace boundaries.

## Main Workflow

1. **Discovery** — Inventory structure, languages, frameworks, build systems, tests, configs, and Git state via [`core/project-discovery.md`](core/project-discovery.md) and [`core/technology-detection.md`](core/technology-detection.md).
2. **Planning & Orchestration** — Select workflow, available agent adapters, and detection modules via [`core/orchestrator.md`](core/orchestrator.md) and [`core/workflow-controller.md`](core/workflow-controller.md).
3. **Detection** — Execute applicable methodologies from [`detection/`](detection/static-analysis.md) across the entire project with heightened focus on changed/untracked files.
4. **Classification & Deduplication** — Normalize findings against [`protocols/finding-schema.md`](protocols/finding-schema.md), [`protocols/evidence-schema.md`](protocols/evidence-schema.md), and [`protocols/severity-schema.md`](protocols/severity-schema.md); apply fingerprinting and root-cause grouping.
5. **Reporting** — Emit technical bug reports and mandatory coverage reports into the project documentation directory using [`agents/reporting-agent.md`](agents/reporting-agent.md) and [`templates/`](templates/bug-report.md).
6. **Repair Planning & Execution** — Prioritize by severity, dependencies, blast radius, and risk; create checkpoints; apply minimal repairs using [`repair/`](repair/repair-planning.md).
7. **Two-Stage Verification** — Run Stage A (fixing-agent verification) and Stage B (independent review) via [`verification/`](verification/independent-review.md).
8. **Completion & Handoff** — Assign strict status (`REPAIR_COMPLETE`, `PROJECT_HEALTHY`, or `INCOMPLETE`) per [`verification/completion-criteria.md`](verification/completion-criteria.md); invoke optional black-box handoff via [`integration/progcheck-handoff.md`](integration/progcheck-handoff.md).

## Adaptive Module Loading

Load **only** the modules required for the current stage to preserve context budget and avoid duplicated instructions:

| Stage | Load Immediately | Load On Demand |
| --- | --- | --- |
| Entry / Resume | `core/orchestrator.md`, `core/workflow-controller.md`, `safety/workspace-boundaries.md` | `core/session-recovery.md` |
| Discovery | `core/project-discovery.md`, `core/technology-detection.md`, `agents/agent-registry.md` | `integration/agent-adapters/adapter-contract.md` |
| Detection | `agents/detection-agent.md`, `protocols/finding-schema.md`, `protocols/evidence-schema.md` | Only applicable `detection/*.md` modules |
| Classification & Report | `protocols/severity-schema.md`, `agents/reporting-agent.md`, `templates/bug-report.md`, `templates/coverage-report.md` | `integration/progcheck-handoff.md` |
| Repair | `agents/repair-agent.md`, `repair/root-cause-analysis.md`, `repair/repair-planning.md`, `repair/rollback.md` | `repair/isolated-repair.md`, `repair/retry-strategy.md`, `agents/conflict-resolution.md` |
| Verification & Close | `agents/verification-agent.md`, `verification/test-strategy.md`, `verification/independent-review.md`, `verification/completion-criteria.md`, `templates/final-report.md` | `verification/regression-validation.md`, `templates/repair-report.md` |

## Core Module Index

- **Core**: [`orchestrator.md`](core/orchestrator.md), [`project-discovery.md`](core/project-discovery.md), [`technology-detection.md`](core/technology-detection.md), [`workflow-controller.md`](core/workflow-controller.md), [`session-recovery.md`](core/session-recovery.md)
- **Agents**: [`agent-registry.md`](agents/agent-registry.md), [`delegation-protocol.md`](agents/delegation-protocol.md), [`conflict-resolution.md`](agents/conflict-resolution.md), [`detection-agent.md`](agents/detection-agent.md), [`reporting-agent.md`](agents/reporting-agent.md), [`repair-agent.md`](agents/repair-agent.md), [`verification-agent.md`](agents/verification-agent.md)
- **Detection**: [`static-analysis.md`](detection/static-analysis.md), [`dynamic-analysis.md`](detection/dynamic-analysis.md), [`test-analysis.md`](detection/test-analysis.md), [`logical-analysis.md`](detection/logical-analysis.md), [`dependency-analysis.md`](detection/dependency-analysis.md), [`security-analysis.md`](detection/security-analysis.md), [`performance-analysis.md`](detection/performance-analysis.md), [`build-analysis.md`](detection/build-analysis.md)
- **Repair**: [`root-cause-analysis.md`](repair/root-cause-analysis.md), [`repair-planning.md`](repair/repair-planning.md), [`isolated-repair.md`](repair/isolated-repair.md), [`retry-strategy.md`](repair/retry-strategy.md), [`rollback.md`](repair/rollback.md)
- **Verification**: [`test-strategy.md`](verification/test-strategy.md), [`regression-validation.md`](verification/regression-validation.md), [`independent-review.md`](verification/independent-review.md), [`completion-criteria.md`](verification/completion-criteria.md)
- **Integration**: [`progcheck-handoff.md`](integration/progcheck-handoff.md), [`adapter-contract.md`](integration/agent-adapters/adapter-contract.md), [`generic-cli-agent.md`](integration/agent-adapters/generic-cli-agent.md), [`sequential-single-agent.md`](integration/agent-adapters/sequential-single-agent.md)
- **Protocols**: [`finding-schema.md`](protocols/finding-schema.md), [`evidence-schema.md`](protocols/evidence-schema.md), [`severity-schema.md`](protocols/severity-schema.md), [`communication-protocol.md`](protocols/communication-protocol.md), [`progress-schema.md`](protocols/progress-schema.md)
- **Workflows**: [`complete-audit.md`](workflows/complete-audit.md), [`detection-only.md`](workflows/detection-only.md), [`repair-cycle.md`](workflows/repair-cycle.md), [`recovery-workflow.md`](workflows/recovery-workflow.md)
- **Templates**: [`bug-report.md`](templates/bug-report.md), [`coverage-report.md`](templates/coverage-report.md), [`repair-report.md`](templates/repair-report.md), [`final-report.md`](templates/final-report.md)
- **Safety**: [`workspace-boundaries.md`](safety/workspace-boundaries.md), [`protected-files.md`](safety/protected-files.md), [`data-preservation.md`](safety/data-preservation.md)
- **Validation**: [`structural-validation.md`](tests/structural-validation.md), [`integration-validation.md`](tests/integration-validation.md), [`scenario-validation.md`](tests/scenario-validation.md)

## Core Safety Requirements

1. Operate strictly inside the authorized workspace boundary ([`safety/workspace-boundaries.md`](safety/workspace-boundaries.md)).
2. Never inspect, print, copy, or commit secret files, tokens, or credentials ([`safety/protected-files.md`](safety/protected-files.md)).
3. Preserve all pre-existing user modifications, untracked files, and unrelated work ([`safety/data-preservation.md`](safety/data-preservation.md)).
4. Never automatically install missing dependencies; report missing tools with manual install instructions.
5. Never execute destructive security testing or unverified rollback commands (`git reset --hard`, `git clean -fd`).
6. Never fabricate evidence, build success, test pass status, or `/progcheck` invocation success.

## Architectural Constants

- **Scanning**: Entire project + extra scrutiny on changed/untracked files.
- **Detection Depth**: Maximum feasible given available local tools and safety constraints.
- **Confidence**: Categorical (`Confirmed`, `High confidence`, `Medium confidence`, `Low confidence`) + uncalibrated numerical score (`0.00–1.00`), strictly separate from verification state.
- **Modification Style**: Minimal and root-cause-driven by default; larger refactors require explicit justification.
- **Completion**: Strict dual status — `REPAIR_COMPLETE` does not imply `PROJECT_HEALTHY`.
