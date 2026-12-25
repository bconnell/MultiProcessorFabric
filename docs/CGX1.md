# CGX1 integration boundary

The [CGX1 public design](https://github.com/bconnell/CGX1) targets a PCIe Gen 6 ×16 host interface with backward interoperability, and independent slot/docked power modes. These are published design targets, not measured hardware compatibility.

MPF must not assume that CGX1 implements MPF wire v1. A future independently tested adapter must translate the host-facing interface, negotiate versions and capabilities, enforce DMA isolation, bind authenticated endpoint identity, and implement ordering, interruption, timeout and reset semantics. The adapter must respect the published CGX1 host slot limits and external dock fallback. The first deliverable is a protocol/transport feasibility specification, followed by a simulator adapter and separate cross-repository acceptance tests.

Current result: no CGX1 integration is implemented or verified. The linked project is not modified by this candidate.
