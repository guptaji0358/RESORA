# Protocol: Evidence Schema

## Purpose

Standardize adaptive, verifiable, secret-free evidence attached to findings, repairs, rollbacks, and completion claims.

## Responsibilities

- Define evidence types matched to defect category (adaptive evidence).
- Require reproducible provenance (command/tool, exit code, output excerpt, or static code snippet).
- Enforce automatic secret redaction before storing or displaying evidence.

## Inputs

- Tool outputs, compiler/test logs, static code slices, stack traces, profiler measurements, or diff excerpts.

## Outputs

- Structured evidence entries referenced by `finding.evidence`, repair logs, and verification records.

## Dependencies

- [`../safety/protected-files.md`](../safety/protected-files.md)

## Execution Conditions

- Applies to every finding, failed repair log, rollback checkpoint, and verification verdict.

## Required Procedures

### Evidence Entry Structure

- `evidence_id`: Unique ID (e.g., `EVD-0001`).
- `type`: `code_snippet` | `tool_output` | `stack_trace` | `test_result` | `build_log` | `benchmark_metric` | `diff_excerpt` | `config_inspection` | `manual_trace`.
- `source`: Tool name + version, file path + line range, or exact command executed.
- `timestamp`: ISO-8601 UTC.
- `exit_code`: Integer or `null` (required for executed commands).
- `artifact_ref`: Relative path to full captured log if truncated.
- `summary`: Redacted excerpt or concise measurement supporting the claim.
- `redacted`: Boolean (`true` if any secret-like pattern was masked as `[REDACTED]`).

### Adaptive Evidence Requirements by Category

- **Static / Logic**: Exact file path, line range, relevant code snippet, and control/data-flow explanation.
- **Dynamic / Test**: Executed command, exit code, assertion failure or stack trace, and input values (sanitized).
- **Build**: Exact build command, compiler/linker error output, and exit code.
- **Dependency**: Manifest/lockfile excerpt, declared vs. installed version, and advisory source (if available locally).
- **Security**: Vulnerable pattern snippet and data-flow path; **never** live exploit payloads or extracted secrets.
- **Performance**: Measurable baseline metric (time, memory, complexity, query/I/O count) whenever feasible; mark qualitative estimates explicitly.

## Failure Handling

- **Secret Pattern Detected**: Mask value immediately with `[REDACTED]`, set `redacted: true`, and do not persist raw unredacted output.
- **Missing Direct Evidence**: Downgrade finding `confidence_category` to `Low confidence` or `Medium confidence` and `verification_status` to `Suspected`.

## Completion Criteria

- Every `Confirmed` or `Reproduced` finding has at least one non-empty, secret-free, provenance-backed evidence entry.
