# Integration Adapter: Generic CLI Tool / Sub-Agent Adapter

## Purpose

Provide an evidence-based adapter template for environments where an external CLI-based coding agent or sub-process tool is genuinely installed and verified during environment discovery.

## Responsibilities

- Detect whether a user-configured CLI agent command exists on `PATH` without assuming any specific vendor binary.
- Pass task envelopes via stdin or workspace-scoped temp files to avoid shell-escaping hazards and secret leakage in process lists.
- Enforce execution timeouts and capture stdout/stderr safely.

## Inputs

- User-supplied or environment-discovered CLI command spec (executable + documented invocation args).
- Validated `TaskEnvelope`.

## Outputs

- Normalized `ResultEnvelope` conforming to [`adapter-contract.md`](adapter-contract.md).

## Dependencies

- [`adapter-contract.md`](adapter-contract.md)
- [`../../safety/workspace-boundaries.md`](../../safety/workspace-boundaries.md)
- [`../../safety/protected-files.md`](../../safety/protected-files.md)

## Execution Conditions

- Active **only** when environment discovery confirms the target CLI executable exists and its invocation interface is explicitly known/documented.

## Required Procedures

1. Run `probe()` using OS-native lookup (`Get-Command` on Windows, `command -v` on POSIX).
2. Do **not** hardcode unverified vendor flags or assume interactive TTY support.
3. Pass context via redacted temp file inside `<report_root>/debug-state/tmp/` and clean it up after collection.
4. Set explicit timeout and verify exit code before parsing output into `ResultEnvelope`.
5. Keep read-only tasks constrained to read-only flags when supported by the tool.

## Failure Handling

- **Executable Not Found / Unknown Interface**: Return `available: false` from `probe()` and fall back cleanly to [`sequential-single-agent.md`](sequential-single-agent.md).
- **Non-Zero Exit or Timeout**: Terminate child process cleanly, preserve redacted stderr, and return `status: failed`.

## Completion Criteria

- Verified CLI invocations produce schema-valid `ResultEnvelope` records without leaking secrets or leaving temp files behind.
