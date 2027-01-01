# Detection Module: Dependency Analysis

## Purpose

Inspect package manifests, lockfiles, version constraints, compatibility, deprecated APIs, conflicts, missing packages, and locally known vulnerability data without automatically installing anything.

## Responsibilities

- Audit declared vs. locked vs. installed dependency versions.
- Detect version conflicts, pinned/unpinned hazards, missing packages, and deprecated APIs.
- Surface known vulnerabilities **only** when reliable local audit tools or advisory data are genuinely available.

## Inputs

- Discovered manifests and lockfiles from [`../core/project-discovery.md`](../core/project-discovery.md).

## Outputs

- Findings with `detection_method: dependency-analysis` and manual installation/upgrade instructions where needed.

## Dependencies

- [`../agents/detection-agent.md`](../agents/detection-agent.md)
- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../safety/protected-files.md`](../safety/protected-files.md)

## Execution Conditions

- Runs whenever package manifests or lockfiles exist. Strictly non-installing.

## Required Procedures

1. Inspect manifests and lockfiles (`package.json`/`package-lock.json`/`pnpm-lock.yaml`, `pyproject.toml`/`requirements*.txt`, `Cargo.toml`/`Cargo.lock`, `go.mod`/`go.sum`, `pom.xml`, `*.csproj`, etc.).
2. Check for:
   - Missing lockfile or manifest/lockfile drift.
   - Conflicting or overly loose/broken version constraints.
   - Missing locally installed dependencies required to build/test.
   - Deprecated/end-of-life runtime or library APIs evidenced in source code.
3. Run offline/non-mutating audit tools only if already installed and safe (never run `npm install`, `pip install`, `cargo update`, etc.).
4. Never fabricate CVEs; cite vulnerability advisories only if genuinely returned by a tool output.
5. Provide copy-pasteable **manual** install commands for missing tools/packages; do not execute them.

## Failure Handling

- **No Network / No Local Advisory DB**: Record vulnerability scan as `limited_offline` in coverage report; still complete manifest/conflict checks.

## Completion Criteria

- All discovered manifests checked; zero packages installed automatically; missing tools listed with manual guidance.
