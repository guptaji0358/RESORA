# Core Module: Technology Detection

## Purpose

Automatically detect programming languages, frameworks, runtimes, package managers, build systems, test runners, linters, and execution environments strictly from repository evidence.

## Responsibilities

- Detect languages from file extensions, shebangs, and compiler configs.
- Identify frameworks and libraries from manifest/lock files and import evidence.
- Identify package managers, build tools, test frameworks, and static analysis binaries installed in the environment.
- Record detected versions and missing tools with non-automatic installation guidance.

## Inputs

- Project inventory from [`project-discovery.md`](project-discovery.md).

## Outputs

- `tech-stack.json` (or structured section inside inventory) containing:
  - `languages` (name, file count, evidence files)
  - `frameworks` (name, manifest evidence, declared version if present)
  - `runtimes_available` (tool, version, path status)
  - `package_managers` and `lockfiles`
  - `build_systems` and `test_frameworks`
  - `static_tools_available` (linters, type checkers, SAST tools)
  - `missing_recommended_tools` (tool name, purpose, manual install hint)

## Dependencies

- [`project-discovery.md`](project-discovery.md)
- [`../safety/protected-files.md`](../safety/protected-files.md)

## Execution Conditions

- Runs immediately after Project Discovery.
- Read-only; must **never** install packages or run untrusted build scripts to detect versions.

## Required Procedures

1. **Evidence-Based Language Detection**
   - Count source extensions across the entire inventory (do not guess from repo name).
   - Never assume a language or framework without file or manifest evidence.
2. **Manifest & Config Inspection**
   - Read safe manifest files only (e.g., `package.json`, `pyproject.toml`, `requirements.txt`, `Cargo.toml`, `go.mod`, `pom.xml`, `build.gradle`, `*.csproj`, `CMakeLists.txt`, `Makefile`, `Dockerfile`, `tsconfig.json`, `pubspec.yaml`, `Gemfile`, `composer.json`).
   - Do **not** read `.env*`, credential stores, or private key files.
3. **Probe Local Tooling (Non-Destructive)**
   - Use cross-platform lookup (`command -v` on POSIX, `Get-Command`/`where` on Windows) and `--version` checks.
   - Check only tools relevant to detected stacks (e.g., `python3`/`pytest`/`ruff`/`mypy`, `node`/`npm`/`pnpm`/`tsc`/`eslint`, `rustc`/`cargo`, `go`, `dotnet`, `java`/`mvn`/`gradle`, `gcc`/`clang`/`cmake`, `git`).
4. **Catalog Missing Capabilities**
   - For every relevant tool absent from the environment, record it in `missing_recommended_tools` with OS-appropriate manual installation commands. Do not execute those commands automatically.

## Failure Handling

- **Version Probe Hangs or Fails**: Timeout probes quickly (5–10s), mark `version: unknown`, and continue.
- **Ambiguous Multi-Stack Repo**: Record every detected sub-project with its root path (e.g., `frontend/`, `backend/`).

## Completion Criteria

- Every listed language, framework, build system, and tool cites concrete file or command evidence.
- Zero automatic installations performed.
- Missing tools are clearly distinguished from available tools.
