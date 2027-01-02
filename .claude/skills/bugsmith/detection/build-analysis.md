# Detection Module: Build Analysis

## Purpose

Verify compilation, linking, type-checking, build configuration, packaging, platform compatibility, and build reproducibility strictly from actual build command evidence.

## Responsibilities

- Run detected build/compile/bundle commands in a safe, non-publishing mode.
- Diagnose compiler, linker, missing build-dependency, packaging, and cross-platform path/script errors.
- Never claim a build succeeded without actual exit-code-0 output evidence.

## Inputs

- Build files and detected build tools from [`../core/technology-detection.md`](../core/technology-detection.md).

## Outputs

- Findings with `detection_method: build-analysis`, exact build command, exit code, and redacted log excerpt.

## Dependencies

- [`../agents/detection-agent.md`](../agents/detection-agent.md)
- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/evidence-schema.md`](../protocols/evidence-schema.md)
- [`../safety/workspace-boundaries.md`](../safety/workspace-boundaries.md)

## Execution Conditions

- Runs whenever compiled languages, bundlers, build manifests, or packaging configs are detected.

## Required Procedures

1. Identify safe local build command (e.g., `npm run build`, `tsc --noEmit`, `cargo build`, `go build ./...`, `dotnet build`, `cmake --build`, `python -m compileall`, `mvn compile`).
2. **Never** run publish/deploy/release commands (`npm publish`, `twine upload`, `docker push`).
3. Inspect for:
   - Compilation, syntax, and type errors.
   - Linker / missing symbol / unresolved import errors.
   - Broken build scripts or stale config paths.
   - Missing build dependencies (report; do not auto-install).
   - Cross-platform hazards (hardcoded `/` vs `\`, case-sensitive imports, OS-specific shell commands).
   - Reproducibility risks (missing lockfiles, floating versions, timestamp/machine-path baking).
4. Record exact exit code and output summary.

## Failure Handling

- **Build Tool Missing**: Mark build check `Blocked` / `tools_unavailable` and provide manual install command.
- **Build Artifact Pollutes User Tree**: Note newly generated build dirs as workflow outputs; do not delete pre-existing build artifacts.

## Completion Criteria

- Actual build result verified with command + exit code (or explicitly marked `Blocked` with reason); never claimed successful without evidence.
