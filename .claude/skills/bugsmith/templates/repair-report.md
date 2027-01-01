# Repair Execution Report

- **Run ID**: `{{RUN_ID}}`
- **Timestamp**: `{{TIMESTAMP}}`
- **Base Git Ref**: `{{BASE_GIT_REF}}`

## Summary

- **Attempted Repairs**: {{ATTEMPTED_COUNT}}
- **Verified Resolved (Stage A + Stage B)**: {{RESOLVED_COUNT}}
- **Rolled Back**: {{ROLLED_BACK_COUNT}}
- **Escalated / Unresolved**: {{ESCALATED_COUNT}}

## Repair Ledger

| Finding ID | Strategy | Risk | Checkpoint | Attempts | Stage A | Stage B | Final Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
{{REPAIR_LEDGER_ROWS}}

## Modified Files (Workflow-Owned)

{{MODIFIED_FILES_LIST}}

## User Baseline Preservation Check

- **Pre-existing User Modified / Untracked Files Preserved**: {{USER_BASELINE_PRESERVED}}
- **Details**: {{PRESERVATION_NOTES}}

## Failed Attempts & Rollback History

{{FAILED_ATTEMPTS_LOG}}
