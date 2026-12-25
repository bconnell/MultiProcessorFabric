# Architecture

## Reference-model contract

The MPF reference model is a single-owner, synchronous, deterministic model. Endpoints are logical identifiers, not physical CPUs. Endpoints start offline and routes start denied. Only the trusted control plane may activate endpoints or grant a directed route. A sender adapter must bind identity to the actual connection; wire fields are not proof of identity.

Each destination owns a bounded FIFO. A successful send commits exactly one message. An invalid configuration, invalid identifier, offline participant, denied route or full queue causes no enqueue. Receiving removes the oldest accepted message. A full queue does not drop or overwrite existing messages. There is no automatic retry or delivery guarantee beyond the in-memory model.

Revocation atomically drops pending messages for that route in the single-owner model. Marking an endpoint offline removes incoming and outgoing pending messages and all incident permissions. Rejoining requires new grants. Unrelated routes and relative FIFO order remain intact. Messages may be lost during reset or revocation by design. No persistent delivery or cryptographic erasure is claimed.

Storage scales to the fixed implementation bounds (16 endpoints × 32 message slots). Send/receive are constant-time ring-buffer operations. Revocation/reset scan bounded queues. No dynamic allocation in the model itself; the test oracle uses standard-library dynamic containers. Concurrent use requires an external serialization layer; thread safety is not claimed.

## Session and memory extensions

The v2 session layer binds a directed link to a live fabric instance and endpoint incarnations. The memory window model is a separate single-owner access-control component. They do not yet share a wire-level memory command or a unified lifecycle coordinator. See [contracts](SESSION_MEMORY.md).

## Hardware research directions

1. Native coherent mode: restrict to CPU and platform combinations with documented multi-socket support; validate vendor interconnect, firmware and OS support.
2. Independent-host mode: separate CPU memory and boot domains; use explicit messages and controlled DMA windows through an appropriate bridge. This does not provide shared process memory or transparent SMP.
3. Future accelerator mode: discover and negotiate capabilities with each endpoint. PCIe/CXL compliance, ordering, isolation and reset semantics must be independently validated against applicable standards.

Do not select unconfirmed consumer processors as the electrical baseline. A motherboard design requires sourced package pinouts, power and reset sequencing, clocking, memory topology, firmware and platform initialization rights. Signal integrity, thermal limits, EMC, safety and manufacturability require dedicated evidence. No physical design is implied by the software model.
