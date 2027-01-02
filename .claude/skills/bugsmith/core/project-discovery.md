# Core Module: Project Discovery

## Purpose

Build a factual, evidence-backed inventory of the entire repository with additional attention to changed, staged, and untracked files before any analysis or modification begins.

## Responsibilities

- Enumerate directory hierarchy and source files while respecting ignore patterns and protected boundaries.
- Identify configuration files, manifests, lockfiles, CI pipelines, test suites, build scripts, and documentation directories.
- Inspect Git repository state (branch, HEAD commit, dirty/staged/untracked files, recent diff summary).
- Flag pre-existing user modifications so later repairs and rollbacks preserve them untouched.
- Identify candidate project documentation location for storing debug reports and progress records.

## Inputs

- Authorized workspace root path.
- Safety exclusion list from [`../safety/protected-files.md`](../safety/protected-files.md).

## Outputs

- `project-inventory.json` (or structured Markdown equivalent) containing:
  - `workspace_root`, `os`, `shell`, `timestamp`
  - `directory_summary`, `total_files_discovered`, `files_excluded` (with reason)
  - `source_files` (grouped by extension/component)
  - `manifests_and_configs`, `test_files`, `build_files`, `doc_files`
  - `git_state` (`is_repo`, `branch`, `head_commit`, `modified_files`, `staged_files`, `untracked_files`, `has_worktree_support`)
  - `high_priority_paths` (changed/untracked files + core entry points)
  - `report_root` (detected docs directory, defaulting to `docs/debugging/`)

## Dependencies

- [`../safety/workspace-boundaries.md`](../safety/workspace-boundaries.md)
- [`../safety/protected-files.md`](../safety/protected-files.md)
- [`../safety/data-preservation.md`](../safety/data-preservation.md)
- [`../protocols/progress-schema.md`](../protocols/progress-schema.md)

## Execution Conditions

- Runs first in `complete-audit` and `detection-only` workflows.
- Read-only stage: must never modify, stage, or clean repository files.

## Required Procedures

1. **Detect Environment & Path Conventions**
   - Identify OS and shell; normalize recorded paths to POSIX-style relative paths (`/`) inside schemas while translating to native paths during command execution.
2. **Walk Directory Tree Safely**
   - Exclude VCS internals (`.git/`), heavy generated/vendor caches (`node_modules/`, `dist/`, `build/`, `.venv/`, `target/`, `__pycache__/`), and protected files from content reading.
   - Still record excluded directories and counts so the coverage report stays accurate.
3. **Inspect Git State (Read-Only)**
   - If Git is available and `.git` exists:
     - Capture current branch and `HEAD` SHA (`git rev-parse --short HEAD`).
     - Capture porcelain status (`git status --porcelain=v1`).
     - Record pre-existing modified, staged, and untracked files as `user_owned_baseline`.
     - Check worktree support (`git worktree list`).
   - If not a Git repo, record `is_repo: false` and note rollback fallback requirements.
4. **Prioritize Changed Files**
   - Mark all modified, staged, and untracked non-protected source/config/test files in `high_priority_paths` for deeper scrutiny without skipping the rest of the repository.
5. **Locate Documentation Directory**
   - Prefer existing `docs/` (creating `docs/debugging/` only when reporting writes outputs). If no `docs/` exists, use `docs/debugging/`.
6. **Persist Inventory Snapshot**
   - Store the inventory reference in the `discovery` stage progress record.

## Failure Handling

- **Unreadable Directory / Permission Error**: Record the skipped path and reason in `files_excluded`; continue scanning accessible paths.
- **Git Missing or Corrupted**: Record `git_state.available: false` and warn downstream repair/rollback modules.
- **Very Large Monorepo**: Inventory top-level packages and prioritize changed files + reachable dependencies; record uninspected subtrees explicitly in coverage limitations.

## Completion Criteria

- Complete inventory written with zero fabricated entries.
- Pre-existing user modifications recorded separately from workflow-owned files.
- All skipped or excluded paths documented with explicit reasons.
