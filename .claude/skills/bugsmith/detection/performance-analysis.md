# Detection Module: Performance Analysis

## Purpose

Identify memory issues, CPU bottlenecks, inefficient algorithms, unnecessary computation, excessive I/O, resource leaks, and blocking operations using measurable evidence whenever possible.

## Responsibilities

- Detect algorithmic and architectural performance hotspots statically and, where safe, dynamically.
- Measure baseline timings/memory/counts when runnable benchmarks or safe reproducers exist.
- Clearly distinguish measured bottlenecks from static complexity estimates.

## Inputs

- Source files, hot paths, loops/queries/I/O handlers, and benchmark scripts if present.

## Outputs

- Findings with `detection_method: performance-analysis`, measured metrics (or explicitly labeled complexity estimates), and targeted optimization recommendations.

## Dependencies

- [`../agents/detection-agent.md`](../agents/detection-agent.md)
- [`../protocols/finding-schema.md`](../protocols/finding-schema.md)
- [`../protocols/evidence-schema.md`](../protocols/evidence-schema.md)

## Execution Conditions

- Runs during `detection` when source code contains data processing, I/O, networking, DB queries, rendering, or resource lifecycles.

## Required Procedures

1. **Algorithmic Complexity**: Detect accidental $O(n^2)$/$O(n^3)$ nested scans, repeated sorting/recomputation inside loops, quadratic string concatenation.
2. **I/O & Queries**: Detect N+1 DB/API queries, unbuffered file reads/writes, missing pagination on unbounded lists, synchronous disk/network calls in loops.
3. **Memory & Resource Leaks**: Unbounded caches/lists, retained event listeners/timers, unclosed handles/streams, loading huge files fully into memory when streaming fits.
4. **Blocking Operations**: Sync blocking calls inside async event loops or UI threads, missing timeouts on network requests.
5. **Measurement**: When safe, capture concrete baseline timing, memory delta, or query count; otherwise tag evidence as `manual_trace` / `estimated_complexity`.

## Failure Handling

- **No Benchmarks / Load Tools Available**: Never fabricate latency numbers; document qualitative algorithmic findings honestly as `High`/`Medium confidence` static findings.

## Completion Criteria

- Hot paths reviewed, measured metrics separated from static complexity estimates, zero fabricated benchmarks.
