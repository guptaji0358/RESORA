# Detection Module: Static Analysis

## Purpose

Inspect source code and configs without executing application code to uncover syntax, type, control-flow, null-safety, resource-management, and API-usage defects.

## Responsibilities

- Run available static analyzers/type checkers/linters suited to the detected tech stack.
- Perform targeted manual code inspection where tools are unavailable or insufficient.
- Prioritize changed/untracked files first, then sweep the full codebase.

## Inputs

- Project inventory and tech stack ([`../core/technology-detection.md`](../core/technology-detection.md)).
- `TaskEnvelope` from [`../agents/detection-agent.md`](../agents/detection-agent.md).

## Outputs

- Findings with `detection_method: static-analysis`, evidence snippets/tool outputs, and coverage delta.

## Dependencies

- [`../agents/detection-agent.md`](../agents/detection-agent.md)
- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/evidence-schema.md`](../protocols/evidence-schema.md)
- [`../safety/protected-files.md`](../safety/protected-files.md)

## Execution Conditions

- Applicable to almost every code repository during `detection`. Purely read-only.

## Required Procedures

1. Identify available static tools from `tech-stack.json` (e.g., `ruff`, `flake8`, `mypy`, `pyright`, `eslint`, `tsc --noEmit`, `cargo check`/`clippy`, `go vet`, `dotnet build --no-restore`, `clang-tidy`).
2. Run tools in non-mutating check mode (never auto-fix during detection).
3. Inspect for:
   - Syntax defects and parse errors.
   - Type inconsistencies and unsafe casts.
   - Unreachable code and dead branches.
   - Incorrect boolean/comparison conditions.
   - Unsafe operations (unchecked indexing, division by zero, unvalidated deserialization hooks).
   - Resource leaks (unclosed files, sockets, DB connections, missing `finally`/`with`/`defer`).
   - Suspicious control flow (swallowed exceptions, missing returns, infinite loops).
   - Potential null/`None`/`undefined` dereferences.
   - Incorrect or deprecated API usage.
4. Distinguish genuine bugs from stylistic nitpicks; do not flood reports with formatting lint noise.

## Failure Handling

- **Tool Unavailable**: Do not install automatically; log tool in `tools_unavailable` and perform manual static inspection on `high_priority_paths` and core modules.
- **Linter Config Error**: Record config defect separately as a `config`/`build` finding.

## Completion Criteria

- All available static checks executed with exit codes captured; skipped files and missing tools documented honestly.
