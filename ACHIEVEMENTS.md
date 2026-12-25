# Engineering achievements

These are reproducible software reference-model achievements, not measured physical hardware performance or manufacturing milestones.

| Achievement | Evidence |
| --- | --- |
| Bounded, directed endpoint fabric | Contract suite exercises 2–16 logical endpoints, queue limit up to 32, FIFO/backpressure and invalid input. |
| Reset and revocation isolation | Contract suite verifies incident-message removal, permissions revoked, unrelated traffic preserved. |
| Deterministic behavioral verification | 100,000 operations checked against a separate deque-based oracle with a fixed seed. |
| Versioned message format | Golden vector, all 65,536 byte-valued endpoint pairs, malformed header tests and 10,000 payload/tag roundtrips. |
| Integrated software workflow | Three logical endpoints exercise message routing, encoding, decoding and result delivery (result = 43). |
| Cross-compiler validation | GCC 14.2 release and Clang 17 debug with ASan/UBSan, six CTest suites each. |

See [Validation](docs/VALIDATION.md) for reproduction commands and limits. No claim of actual simultaneous physical CPU operation, native coherence, GPU integration or hardware throughput is made.

## v0.2.0 extensions

| Achievement | Evidence |
| --- | --- |
| Session integrity | CRC-32 golden vector, all 352 single-bit changes of a representative 44-byte frame, 44 truncated lengths rejected. |
| Ordered delivery | 10,000 sequenced deliveries; duplicate, future sequence, spoofed identity, stale epoch, reset and full-queue cases. |
| Isolated memory windows | 50,000 randomized operations against a separate byte-array oracle; complete snapshot comparison after every operation, permission and bounds checks, reset and stale handles. |

These are reference-model results only. CRC is not cryptographic authentication.

## Integrated lifecycle candidate (December 25, 2026)

The existing reference fabric and memory models now expose a single-owner `EndpointDomain` interface that applies an endpoint reset across both without returning mutable subsystem references. The integrated regression and six existing suites passed using GCC 14.2 under optimization and ASan/UBSan (leak detection unavailable). A receiver cannot reopen on a different fabric even after close. See [Validation](docs/VALIDATION.md) for exact scope and open gates.
