# Final Debugging & Repair Report

- **Run ID**: `{{RUN_ID}}`
- **Timestamp**: `{{TIMESTAMP}}`
- **Workflow Mode**: `{{WORKFLOW_MODE}}`
- **Environment**: `{{OS}}` / `{{SHELL}}` / Git: `{{GIT_STATUS}}`
- **Agent Execution Mode**: `{{AGENT_EXECUTION_MODE}}`

## Strict Project Status

- **REPAIR_COMPLETE**: `{{REPAIR_COMPLETE}}`
- **PROJECT_HEALTHY**: `{{PROJECT_HEALTHY}}`
- **OVERALL**: `{{OVERALL_STATUS}}` *(must be `PROJECT_HEALTHY`, `REPAIR_COMPLETE` with notes, or `INCOMPLETE`)*
- **Justification**: {{STATUS_JUSTIFICATION}}

## Findings Summary

| Severity | Open | Verified Resolved | Escalated | Blocked | Duplicate |
| --- | --- | --- | --- | --- | --- |
{{FINDINGS_SUMMARY_ROWS}}

## Root-Cause Groups

{{ROOT_CAUSE_GROUPS_LIST}}

## Verification & Coverage Highlights

- **Coverage Report**: `{{COVERAGE_REPORT_PATH}}`
- **Repair Report**: `{{REPAIR_REPORT_PATH}}`
- **Files Inspected / Discovered**: {{FILES_INSPECTED}} / {{FILES_DISCOVERED}}
- **Tests Executed**: {{TESTS_EXECUTED}} (Pass: {{TESTS_PASSED}}, Fail: {{TESTS_FAILED}}, Skip: {{TESTS_SKIPPED}})

## External `/progcheck` Integration Status

- **Status**: `{{PROGCHECK_STATUS}}` *(black-box boundary; private internals never accessed)*
- **Handoff Bundle**: `{{HANDOFF_BUNDLE_PATH}}`
- **Notes**: {{PROGCHECK_NOTES}}

## Remaining Risks, Blockers & Limitations

{{REMAINING_LIMITATIONS}}

## Recommended Next Actions

{{NEXT_ACTIONS}}
