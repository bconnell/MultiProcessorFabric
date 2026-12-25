# Goal and acceptance ledger

Parent goal: a modular, expandable multiprocessor motherboard and interconnect with independent verification and a CGX1 integration path. A child is complete only for its explicit acceptance scope. Physical completion is not implied by software milestones.

| ID | Dependency | Deliverable / acceptance | State |
| --- | --- | --- | --- |
| G01 | None | License matches CGX1; public metadata prepared | Locally verified (license); remote metadata pending |
| G02 | G01 | Bounded message model, default-deny, FIFO, reset/revocation | Locally verified |
| G03 | G02 | Versioned codec, golden vector, malformed input and endpoint bounds | Locally verified |
| G04 | G02–03 | Integrated reference demo and independent behavioral oracle | Locally verified; external reviewer not yet available |
| G05 | G04 | Transport research, capability negotiation, session/reset/replay model | Reference session verified; physical transport and persistent peer identity open |
| G06 | G05 | Memory access windows, consistency and DMA isolation model | Reference windows verified; physical DMA, ordering and integration open |
| G07 | G05–06 | Multi-host runtime, synchronization, scheduling and performance measurement | Open |
| G08 | G05–07 | CGX1 adapter and cross-project acceptance | Open |
| G09 | G05–08 | RTL protocol, formal properties, simulation/synthesis | Open |
| G10 | G05–09 | Processor/platform selection, firmware and motherboard schematics | Open; vendor data required |
| G11 | G10 | Power, thermal, PCB, signal/power integrity and manufacturing review | Open; platform selection and tool access required |
| G12 | G10–11 | Prototype and physical acceptance | Blocked on design, equipment and fabrication |
| G13 | All applicable local gates | Exact-candidate public release/PR | Blocked pending full governance reconciliation |

For each active goal: inspect evidence and dependencies, define acceptance criteria, implement, integrate, attack, validate, document, and recheck. Decompose unresolved goals recursively; preserve completed evidence, retry only with a materially different correction, and stop a failing branch when further work requires unavailable authority or hardware. Continue independent unblocked branches. Maintain single-writer authority over the candidate. Do not change an acceptance test to hide a failure; explain and separately review any correction to the test contract.

Before publication, reconcile the complete authoritative project governance outside the public tree, verify the exact candidate, and repeat impacted and parent acceptance gates. No automatic publication is implemented.

## Recursive child checkpoints (v0.2.0)

| Child | Acceptance scope | State |
| --- | --- | --- |
| G05.1 | Version intersection and required feature | Verified locally |
| G05.2 | Frame CRC, sequence, trusted identity and reset generation | Verified locally |
| G05.3 | Transport binding, peer authentication, persistence, retransmission policy | Open |
| G06.1 | Window ownership, directional permission, range checks, generation and zeroing | Verified locally |
| G06.2 | Integrated lifecycle, wire-level memory operations, DMA mapping, ordering | Integrated single-owner lifecycle implemented; wire-level memory, DMA and ordering open |

Resume G05.3 and G06.2; then G07 and G08. All parent goals remain open until all applicable children and independent acceptance pass.
