# Repair Module: Root-Cause Analysis

## Purpose

Establish the verified underlying cause of a defect — and distinguish it from surface symptoms — before any repair code is planned or written.

## Responsibilities

- Confirm the finding's status and trace backward from symptom to originating fault.
- Identify all affected components, callers, contracts, and related findings sharing the root cause.
- Decide whether grouped findings belong to one root-cause fix (`RCG-*`) or separate defects.

## Inputs

- Confirmed/reproduced (or triaged suspected) finding record and its evidence.

## Outputs

- Documented root-cause statement, affected component map, dependency list, and linked `RCG-*` references.

## Dependencies

- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/evidence-schema.md`](../protocols/evidence-schema.md)

## Execution Conditions

- Mandatory prerequisite before modifying code in [`repair-planning.md`](repair-planning.md).

## Required Procedures

1. Reproduce or confirm the failure path using attached evidence.
2. Ask "why" iteratively across data flow, control flow, assumptions, and configuration until reaching the smallest controllable defect origin.
3. Map callers, downstream consumers, and implicit contracts impacted by changing the origin.
4. Check if other findings share the same origin; link them under one `RCG-*` group while preserving every occurrence record.
5. Reject symptom-masking fixes (e.g., blanket `try/except: pass`) unless explicitly justified as temporary defensive containment.

## Failure Handling

- **Root Cause Ambiguous / Unreproducible**: Do not guess and patch blindly; keep finding `Suspected` or `Not reproducible`, document investigative notes, and escalate or request additional repro context.

## Completion Criteria

- Clear, evidence-backed root cause and affected-component boundary documented prior to repair planning.
