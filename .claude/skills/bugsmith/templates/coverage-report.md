# Mandatory Coverage Report

- **Run ID**: `{{RUN_ID}}`
- **Workspace**: `{{WORKSPACE_ROOT}}`
- **Timestamp**: `{{TIMESTAMP}}`
- **Execution Mode**: `{{EXECUTION_MODE}}` *(parallel / sequential single-agent fallback)*

## Actual Coverage Summary

| Metric | Actual Count | Notes |
| --- | --- | --- |
| Files discovered | {{FILES_DISCOVERED}} | Excludes VCS internals |
| Files inspected | {{FILES_INSPECTED}} | Directly read or tool-scanned |
| Files skipped | {{FILES_SKIPPED}} | See reasons below |
| Tests executed | {{TESTS_EXECUTED}} | Passed: {{TESTS_PASSED}}, Failed: {{TESTS_FAILED}}, Skipped: {{TESTS_SKIPPED}} |

## Estimated Coverage (Clearly Separated from Actual)

- **Estimated Functional Coverage**: {{ESTIMATED_COVERAGE_NOTE}} *(label `N/A` if not defensibly measurable)*

## Skipped Files & Reasons

{{SKIPPED_FILES_TABLE}}

## Detection Methods Attempted

| Methodology | Status | Agent / Adapter | Tools Used |
| --- | --- | --- | --- |
{{DETECTION_METHODS_ROWS}}

## Unavailable Tools & Manual Install Hints

{{UNAVAILABLE_TOOLS_TABLE}}

## Components Covered

{{COMPONENTS_COVERED_LIST}}

## Remaining Limitations

{{LIMITATIONS_LIST}}

> This report does **not** claim exhaustive defect detection merely because all planned tools ran.
