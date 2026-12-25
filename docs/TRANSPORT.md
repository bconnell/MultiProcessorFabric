# Transport feasibility: independent-host mode

Candidate physical path: a PCIe nontransparent bridge (NTB) or suitable multi-endpoint bridge with separate CPU boot and memory domains. The Linux NTB driver API exposes memory translation windows and signaling registers; the PCI endpoint framework offers a documented NTB function for appropriate controllers. These are a basis for a prototype, not a claim that arbitrary desktop CPU root ports can be connected directly.

The first implementation should be transport-neutral and exercise two processes over a bounded authenticated channel before attempting a bridge. A hardware adapter must qualify actual controller support, window alignment and size, address translation, IOMMU containment, DMA ownership, signaling, posted writes and memory barriers, reset handling and interrupt delivery. It must not trust frame-supplied peer identity. Measure throughput, p50/p99 latency and recovery under load; verify independently against the software contract. Do not enable arbitrary physical-address access.

CXL memory sharing is a separate candidate that requires compatible hosts and devices; it is not a universal way to turn consumer CPUs into a coherent SMP system. Native coherent multisocket mode remains dependent on documented processor and platform support.

## Primary references

- [Linux NTB driver API](https://www.kernel.org/doc/html/latest/driver-api/ntb.html)
- [Linux PCI NTB endpoint function](https://docs.kernel.org/PCI/endpoint/pci-ntb-function.html)
- [Linux PCI endpoint framework](https://www.kernel.org/doc/html/latest/PCI/endpoint/index.html)
- [CXL consortium: device ecosystem and shared memory](https://computeexpresslink.org/blog/questions-from-a-look-into-the-cxl-device-ecosystem-and-the-evolution-of-cxl-use-cases-webinar-1065/)

Status: documentation-based feasibility; controller, board and physical transport not selected or tested.
