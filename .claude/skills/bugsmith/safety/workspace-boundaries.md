# Safety Module: Workspace Boundaries

## Purpose

Restrict all reading, execution, and modification strictly to the user-authorized project workspace while preserving autonomous workflow execution inside that boundary.

## Responsibilities

- Canonicalize and validate every target path before file access or command execution.
- Block path traversal (`../`), symlink escapes, and access to OS/user home directories outside the authorized workspace.
- Permit temporary skill outputs only inside the designated project docs/state directory or OS temp directory when explicitly needed and cleaned up.

## Inputs

- Authorized workspace root path.
- Candidate path or command working directory from any agent.

## Outputs

- Allow/deny decision with normalized path or explicit boundary violation record.

## Dependencies

- None (foundational safety layer).

## Execution Conditions

- Checked at workflow entry and before every file write, delete, patch, or command execution.

## Required Procedures

1. **Resolve Canonical Paths**
   - Resolve relative paths against the workspace root; handle Windows drive letters (`C:\`, `D:\`), case-insensitivity, and POSIX symlinks.
2. **Enforce Containment**
   - Confirm the resolved target starts with the resolved workspace root boundary.
   - Reject any target resolving outside the workspace (e.g., `~/.ssh`, `~/.aws`, system folders, unrelated sibling projects).
3. **Autonomous Execution Inside Boundary**
   - Do not ask routine approval for normal source edits inside the authorized workspace during approved repair workflows, provided checkpoints and protected-file rules are satisfied.
4. **Cross-Platform Path Safety**
   - Quote paths containing spaces on Windows PowerShell/CMD and POSIX shells.

## Failure Handling

- **Boundary Violation Attempt**: Deny immediately, do not execute, record violation in the stage error log, and escalate if required to proceed.

## Completion Criteria

- 100% of file operations and commands executed by the workflow remain inside the authorized workspace.
