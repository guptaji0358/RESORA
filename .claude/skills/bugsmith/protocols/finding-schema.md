# Protocol: Finding Schema

## Purpose

Define the single canonical schema for every software defect finding across detection, classification, deduplication, reporting, repair, verification, and `/progcheck` handoff.

## Responsibilities

- Standardize all mandatory fields for individual findings and parent root-cause groups.
- Enforce unique, stable Finding IDs.
- Keep `confidence` (category + uncalibrated score) strictly separated from `verification_status`.
- Preserve individual occurrences when grouped under a parent root cause.

## Inputs

- Raw detections from any `detection/*.md` methodology.
- Consolidation outputs from the Orchestrator / Classification stage.

## Outputs

- Validated finding records (JSON/YAML or structured Markdown tables adhering identically to these keys).

## Dependencies

- [`evidence-schema.md`](evidence-schema.md)
- [`severity-schema.md`](severity-schema.md)

## Execution Conditions

- Required whenever a finding is created, merged, updated, repaired, or verified.

## Required Procedures

### Canonical Finding Fields (All 23 Required)

| Field | Type | Description / Allowed Values |
| --- | --- | --- |
| `finding_id` | string | Unique ID, e.g. `DBG-0001` (occurrence) or `RCG-0001` (root-cause group). |
| `title` | string | Concise, specific defect title (max 100 chars). |
| `category` | enum | `static`, `dynamic`, `test`, `logic`, `dependency`, `security`, `performance`, `build`, `config`, `documentation`. |
| `severity` | enum | `Critical`, `High`, `Medium`, `Low`, `Informational` (per [`severity-schema.md`](severity-schema.md)). |
| `confidence_category` | enum | `Confirmed`, `High confidence`, `Medium confidence`, `Low confidence`. |
| `confidence_score` | float | Uncalibrated score in `[0.00, 1.00]`; **must** carry note `calibrated: false` unless a defensible calibration exists. |
| `verification_status` | enum | `Confirmed`, `Reproduced`, `Suspected`, `Not reproducible`, `Blocked`, `Resolved`, `Regression detected`. |
| `file_path` | string | POSIX-relative path within workspace (or `project-wide` / manifest path). |
| `line_range` | string | `start-end` (e.g., `42-58`), `42`, or `N/A` if non-line-based. |
| `affected_component` | string | Module, service, package, class, or function name. |
| `root_cause` | string | Underlying defect cause (or `Pending investigation` if suspected). |
| `technical_explanation` | string | Clear engineering explanation of why and how the defect occurs. |
| `evidence` | list | Array of structured evidence objects per [`evidence-schema.md`](evidence-schema.md). |
| `reproduction_steps` | list | Exact ordered steps/commands to reproduce (redacted of any secrets). |
| `expected_behavior` | string | Correct behavior according to spec, tests, contract, or safe defaults. |
| `actual_behavior` | string | Observed defective behavior. |
| `impact` | string | Concrete technical, user, security, or operational impact. |
| `dependencies` | list | IDs of prerequisite findings, packages, or services. |
| `recommended_repair` | string | Minimal, root-cause-oriented fix recommendation. |
| `related_findings` | list | Linked occurrence IDs, parent `RCG-*` ID, or duplicate IDs. |
| `detection_method` | enum | `static-analysis`, `dynamic-analysis`, `test-analysis`, `logical-analysis`, `dependency-analysis`, `security-analysis`, `performance-analysis`, `build-analysis`. |
| `timestamp` | string | ISO-8601 UTC timestamp of creation/last update. |
| `lifecycle_status` | enum | `open`, `triaged`, `planned`, `in_repair`, `pending_verification`, `verified_resolved`, `escalated`, `wont_fix`, `duplicate`. |

### Fingerprint & Root-Cause Grouping Rules

- **Fingerprint key**: hash of normalized `(file_path, normalized_code_region, error_signature, execution_path, category)`.
- **Duplicate detection**: Exact or near-exact fingerprint match marks the newer entry `lifecycle_status: duplicate` and links `related_findings` to the canonical finding without deleting evidence.
- **Root-cause grouping**: Shared underlying defect creates a parent `RCG-XXXX` record whose `related_findings` lists all preserved child `DBG-XXXX` occurrences. Never merge unrelated bugs merely because they share a symptom (e.g., two different null dereferences returning HTTP 500).

## Failure Handling

- **Missing Required Field**: Reject incomplete record back to the originating agent; never fabricate missing reproduction steps or evidence.
- **Conflicting Verification vs. Confidence**: Keep them distinct (e.g., `confidence_category: High confidence` + `verification_status: Not reproducible` is valid and honest).

## Completion Criteria

- All persisted findings validate against the 23 required fields with zero schema errors.
- Every duplicate or grouped finding preserves bidirectional references in `related_findings`.
