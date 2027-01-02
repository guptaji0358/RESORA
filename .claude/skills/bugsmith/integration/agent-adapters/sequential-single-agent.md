# Integration Adapter: Sequential Single-Agent Fallback

## Purpose

Provide a guaranteed, zero-external-dependency fallback adapter when the runtime offers only a single coding agent instance without parallel sub-agent orchestration.

## Responsibilities

- Execute all 12 logical agent roles sequentially in dependency order inside one host agent session.
- Enforce strict role-boundary context switching so Stage B (`Independent Verification Agent`) critically re-evaluates raw diffs and evidence without rubber-stamping Stage A.
- Maintain full protocol compatibility (`TaskEnvelope`, `ResultEnvelope`, progress records, checkpoints).

## Inputs

- Validated `TaskEnvelope` from the Orchestrator.

## Outputs

- Normalized `ResultEnvelope` with `execution_mode: sequential_fallback` noted in metadata.

## Dependencies

- [`adapter-contract.md`](adapter-contract.md)
- [`../../agents/agent-registry.md`](../../agents/agent-registry.md)

## Execution Conditions

- Default fallback whenever parallel sub-agent execution is unavailable or unverified.

## Required Procedures

1. Load only the active role's required modules for the current `TaskEnvelope`.
2. Record role entry and exit distinctly in the stage progress record.
3. Before starting Stage B (`verification-agent`), re-read the original finding and raw `git diff` from disk; do not rely solely on memory of Stage A's edit rationale.
4. Explicitly document `single_agent_sequential_fallback` in the coverage report and final report so transparency regarding independence limits is preserved.

## Failure Handling

- **Context Pressure**: Persist intermediate findings/evidence to disk immediately, unload completed stage modules, and load only the next stage's modules.

## Completion Criteria

- Workflow completes sequentially with honest transparency noting that logical separation was used instead of separate physical model instances.
