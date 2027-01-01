# Integration Adapter: Common Adapter Contract

## Purpose

Define the universal, coding-agent-agnostic contract that every concrete agent adapter must implement so the Orchestrator never hardcodes assumptions about specific agent commands.

## Responsibilities

- Standardize capability discovery (`supports_parallel`, `supports_write`, `supports_shell`, `supported_os`).
- Standardize task dispatch, timeout enforcement, cancellation, and structured result collection.
- Provide graceful fallback selection when an adapter is unavailable.

## Inputs

- Environment capability probe and [`../../protocols/communication-protocol.md`](../../protocols/communication-protocol.md) `TaskEnvelope`.

## Outputs

- Adapter capability descriptor and normalized `ResultEnvelope`.

## Dependencies

- [`../../agents/agent-registry.md`](../../agents/agent-registry.md)
- [`../../protocols/communication-protocol.md`](../../protocols/communication-protocol.md)

## Execution Conditions

- Required before binding any logical role in [`../../agents/agent-registry.md`](../../agents/agent-registry.md) to an execution backend.

## Required Procedures

### Required Adapter Interface Operations

1. `probe() -> CapabilityDescriptor`
   - Must verify availability with non-destructive checks (never invent unsupported flags).
   - Returns: `adapter_id`, `available`, `supports_parallel`, `supports_worktree_isolation`, `supports_shell`, `os_targets`, `notes`.
2. `dispatch(task_envelope) -> ExecutionHandle`
   - Accepts a valid `TaskEnvelope`; honors `scope_paths`, `timeout`, and read-only constraints.
3. `collect(handle) -> ResultEnvelope`
   - Captures structured output, exit code, artifacts written, and redacted errors.
4. `cancel(handle) -> CancelStatus`
   - Terminates safely without leaving dangling locks or corrupted files.

### Cross-Platform Requirements

- Must handle Windows (`D:\path\to\file`, PowerShell/CMD quoting), Linux (`/path/to/file`, POSIX sh/bash), and macOS (`/path/to/file`, zsh/bash).
- No hardcoded Unix-only utilities (`grep`, `sed`, `awk`) without cross-platform alternatives or explicit `probe()` checks.

## Failure Handling

- **Adapter Unavailable or Fails Probe**: Mark `available: false` and automatically fall back to [`sequential-single-agent.md`](sequential-single-agent.md).

## Completion Criteria

- Adapter implements all 4 interface operations and truthfully reports its actual verified capabilities.
