# Detection Module: Logical Analysis

## Purpose

Deeply reason through algorithms, assumptions, conditionals, state machines, data transformations, concurrency, boundaries, and execution sequences to catch defects static linters miss.

## Responsibilities

- Trace critical business logic, state transitions, and changed code paths step by step.
- Verify invariants, preconditions, postconditions, and boundary conditions.
- Identify race conditions, ordering bugs, off-by-one errors, and flawed error-recovery logic.

## Inputs

- Source files prioritized from `high_priority_paths` plus core modules and data-flow boundaries.

## Outputs

- Findings with `detection_method: logical-analysis`, step-by-step trace evidence, and root-cause hypotheses.

## Dependencies

- [`../agents/detection-agent.md`](../agents/detection-agent.md)
- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/evidence-schema.md`](../protocols/evidence-schema.md)

## Execution Conditions

- Runs during `detection` on changed code, core modules, parsers, auth/payment/state logic, and reported failure areas.

## Required Procedures

1. Trace **algorithms & math**: off-by-one errors, integer overflow/precision loss, rounding errors, wrong operator precedence, broken loop termination.
2. Check **assumptions & invariants**: implicit non-empty lists, sorted inputs, single-tenant assumptions, trusted external payloads.
3. Audit **conditional logic**: inverted guards, missing `else`/default branches, De Morgan mistakes, shadowed conditions.
4. Trace **state management**: illegal state transitions, partial updates on failure, missing rollback/cleanup, stale snapshots.
5. Inspect **data transformations**: encoding/charset loss, timezone bugs, unit mismatches, schema truncation, key collisions.
6. Check **concurrency & sequence**: check-then-act (TOCTOU) races, unawaited async calls, shared mutable state without locks, non-idempotent retries.
7. Be honest with confidence: analytical bugs without runtime proof stay `Suspected` until reproduced.

## Failure Handling

- **Missing Business Specification**: State assumptions explicitly and classify ambiguous intent as `Medium confidence` / `Suspected` rather than declaring it a confirmed bug.

## Completion Criteria

- Core logic and all `high_priority_paths` traced with documented reasoning; speculative suspicions clearly marked.
