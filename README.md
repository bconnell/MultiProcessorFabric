# MultiProcessorFabric (MPF)

MultiProcessorFabric is an experimental engineering project exploring modular computing systems in which multiple physical processors, memory resources and accelerators operate cooperatively through a scalable communication fabric.

**Current status: executable software reference model.** No MPF motherboard or silicon has been fabricated. The model provides logical message passing, not native cache-coherent SMP, real PCIe/CXL transport, or demonstrated multi-host operation. It is not production or manufacturing ready.

## Implemented reference capabilities

- Two to sixteen logical endpoints and one to thirty-two queued messages per endpoint, with fixed storage.
- Explicit endpoint activation, default-deny directed authorization, FIFO delivery and bounded backpressure.
- Permission revocation and endpoint reset purge incident messages without discarding unrelated traffic.
- Versioned 24-byte message codec with strict structural validation and explicit little-endian encoding.
- Negotiated v2 sessions with CRC-32, sequence checks, backpressure-safe retry and endpoint-reset invalidation.
- Sixteen fixed-size memory windows with owner-controlled permissions, generation handles, zero-on-release in the model and bounds checks.
- Integrated single-owner endpoint lifecycle for message queues, sessions, and memory windows.
- End-to-end three-endpoint software demonstration and reproducible contract/oracle tests.

## Build and verify

Requirements: CMake 3.20 or newer and a C++20 compiler. No external C++ libraries or network downloads are required.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

For GCC or Clang, configure a separate build with `-DMPF_SANITIZERS=ON` for address and undefined behavior checks. Windows/MSVC support is a target, not yet verified.

## Engineering documentation

- [Architecture and limitations](docs/ARCHITECTURE.md)
- [Experimental message format](docs/PROTOCOL.md)
- [Session and memory contracts](docs/SESSION_MEMORY.md)
- [Transport feasibility](docs/TRANSPORT.md)
- [CGX1 integration boundary](docs/CGX1.md)
- [Goal and acceptance ledger](docs/GOALS.md)
- [Validation](docs/VALIDATION.md)
- [Verified engineering achievements](ACHIEVEMENTS.md)
- [Security](SECURITY.md)
- [License](LICENSE)

Copyright (c) 2026 Brandon Connell. Distributed under the MIT License.
