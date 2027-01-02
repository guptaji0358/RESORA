# Detection Module: Security Analysis

## Purpose

Perform safe, non-destructive static and configuration security analysis to identify injection flaws, auth/access defects, insecure handling, unsafe deserialization, secret exposure, and misconfigurations.

## Responsibilities

- Inspect attack surfaces, trust boundaries, auth middleware, input handling, and configs.
- Identify secret exposure **without** copying or printing actual secret values.
- Never perform destructive, unauthorized, or active exploitation testing.

## Inputs

- Source files, configs, manifests, and API route definitions from Discovery.

## Outputs

- Findings with `detection_method: security-analysis`, redacted evidence snippets, and remediation guidance.

## Dependencies

- [`../agents/detection-agent.md`](../agents/detection-agent.md)
- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/severity-schema.md`](../protocols/severity-schema.md)
- [`../safety/protected-files.md`](../safety/protected-files.md)

## Execution Conditions

- Runs during `detection` across all codebases, especially web/API/CLI/auth/data-handling projects.

## Required Procedures

1. **Injection Vectors**: SQL/NoSQL injection, command injection (`shell=True`, string-concatenated shell commands), XSS (`innerHTML`, unescaped templates), template injection, path traversal (`../`), SSRF.
2. **Authentication & Authorization**: Missing auth checks, broken access control/IDOR, weak password hashing, predictable tokens, insecure session/cookie flags.
3. **Insecure Data Handling & Deserialization**: Unsafe `eval`/`exec`/`pickle`/`yaml.load` (without SafeLoader), XXE, prototype pollution, unvalidated redirects.
4. **Secret Exposure**: Detect hardcoded keys/tokens/passwords patterns in source/configs; record **file path, line range, and secret type only** — always replace values with `[REDACTED]`.
5. **Insecure Configurations**: Wildcard CORS with credentials, debug mode enabled for prod, disabled TLS verification (`verify=False`), overly permissive file modes.
6. Run installed SAST tools (e.g., `bandit`, `semgrep`) in read-only mode if available.

## Failure Handling

- **Protected File Encountered**: Do not read secret contents; record only metadata warning if tracked in Git.
- **No SAST Binary Installed**: Log missing tool and complete manual pattern + data-flow security review.

## Completion Criteria

- All priority security categories reviewed non-destructively; zero secret values disclosed in any output.
