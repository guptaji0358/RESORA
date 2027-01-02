# Safety Module: Protected Files & Secret Hygiene

## Purpose

Protect credentials, secret files, sensitive environment configurations, and user-owned private settings from unauthorized modification, exposure, or accidental commit.

## Responsibilities

- Maintain the deny-list patterns for sensitive files and secret values.
- Prevent reading secrets into agent context or embedding them in reports/logs.
- Prevent overwriting protected configuration values during autonomous repair.

## Inputs

- Candidate file paths and command output streams.

## Outputs

- Protection classification (`allow_read_write`, `read_only`, `deny_content_read`) and redacted output strings.

## Dependencies

- [`workspace-boundaries.md`](workspace-boundaries.md)

## Execution Conditions

- Enforced during discovery, detection (especially security analysis), reporting, repair, and inter-agent communication.

## Required Procedures

1. **Protected File Patterns (Deny Content Read / Never Overwrite)**
   - Secret env files: `.env`, `.env.local`, `.env.production`, `.env.*` (templates like `.env.example` may be read-only inspected if free of real secrets).
   - Keys & certificates: `*.pem`, `*.key`, `*.pfx`, `*.p12`, `id_rsa*`, `id_ed25519*`, `*.jks`, `*.keystore`.
   - Auth/credential configs: `credentials.json`, `secrets.json`, `secrets.yaml`, `.npmrc` (if containing tokens), `.pypirc`, `.netrc`, `kubeconfig`.
2. **Secret Redaction Patterns**
   - Replace matches resembling API keys, bearer tokens, passwords, private key headers, cloud access keys, or DB connection strings with `[REDACTED]` before logging or reporting.
3. **Read-Only Sensitive Configs**
   - Production deployment configs, IAM policies, and CI secret definitions may be flagged as findings without autonomous mutation unless explicitly authorized.
4. **No Asking for Secrets**
   - Never ask the user to paste authentication tokens, API keys, or passwords into chat.

## Failure Handling

- **Accidental Secret Encounter**: Immediately stop echoing the line, redact in memory/logs, record only the file path + secret-type finding (not the value), and advise rotation if exposed in VCS history.

## Completion Criteria

- Zero secret values appear in reports, progress files, diffs, or agent messages.
- Zero protected files are overwritten or committed by the workflow.
