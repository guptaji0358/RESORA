# Agent Module: Agent Registry

## Purpose

Define the 12 logical agent roles, their capabilities, selection criteria, and fallback mapping when fewer physical model instances or no parallel execution exist.

## Responsibilities

- Maintain the canonical catalog of logical roles and allowed write permissions.
- Guide adaptive agent selection based on project complexity, tech stack, defect categories, dependencies, available tools, and runtime constraints.
- Map logical roles to actual detected adapters (never assuming unverified parallel support).

## Inputs

- Technology detection output ([`../core/technology-detection.md`](../core/technology-detection.md)).
- Runtime capability probe (available CLI tools, sub-agent APIs, CPU/memory constraints).

## Outputs

- Active `agent-assignment-table` mapping logical roles to concrete adapters, execution mode (`parallel` | `sequential`), and module sets.

## Dependencies

- [`delegation-protocol.md`](delegation-protocol.md)
- [`../integration/agent-adapters/adapter-contract.md`](../integration/agent-adapters/adapter-contract.md)

## Execution Conditions

- Built during Orchestrator planning after Discovery and updated if an adapter fails or degrades.

## Required Procedures

### Logical Agent Catalog

| # | Logical Role | Access | Primary Modules |
| --- | --- | --- | --- |
| 1 | Discovery Agent | Read-only | `core/project-discovery.md`, `core/technology-detection.md` |
| 2 | Static Analysis Agent | Read-only | `detection/static-analysis.md` |
| 3 | Dynamic Analysis Agent | Read + Safe Exec | `detection/dynamic-analysis.md` |
| 4 | Logic Analysis Agent | Read-only | `detection/logical-analysis.md` |
| 5 | Security Analysis Agent | Read-only | `detection/security-analysis.md` |
| 6 | Dependency Analysis Agent | Read-only | `detection/dependency-analysis.md` |
| 7 | Performance Analysis Agent | Read + Safe Exec | `detection/performance-analysis.md` |
| 8 | Test Analysis Agent | Read + Test Exec | `detection/test-analysis.md` |
| 9 | Build Analysis Agent | Read + Build Exec | `detection/build-analysis.md` |
| 10 | Reporting Agent | Docs Write | `agents/reporting-agent.md`, `templates/*.md` |
| 11 | Repair Agent | Scoped Write | `agents/repair-agent.md`, `repair/*.md` |
| 12 | Independent Verification Agent | Read + Test Exec | `agents/verification-agent.md`, `verification/*.md` |

### Selection Rules

- Skip specialized agents whose domain has zero relevance (e.g., skip Build Analysis for a pure Markdown/JSON repo without build tooling) and document the skip reason in coverage.
- Always separate **Repair Agent** and **Independent Verification Agent** logically — even under single-agent sequential fallback, Stage B must run as a fresh, independent review pass against raw diffs and executed test outputs rather than accepting Stage A's summary.

## Failure Handling

- **No External Parallel Agents Available**: Automatically bind roles to [`../integration/agent-adapters/sequential-single-agent.md`](../integration/agent-adapters/sequential-single-agent.md) and execute sequentially.

## Completion Criteria

- Every active stage has an explicitly assigned logical role, verified adapter, access level, and loaded module list.
