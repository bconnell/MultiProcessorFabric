# Validation

## Executed on the candidate, November 26, 2026

| Environment | Result |
| --- | --- |
| Linux GCC 14.2.0 Release, warnings as errors | 6/6 CTest suites passed |
| Linux Clang 17.0.0 Debug, ASan/UBSan, warnings as errors | 6/6 CTest suites passed |

Tests: `fabric_contract`, `fabric_reference_oracle`, `fabric_demo`, `wire_contract`, `session_contract`, `memory_contract`. The oracle uses a separate deque implementation, not an external human or independent execution provider. Tests are deterministic. The demo is a simulated three-endpoint workflow and does not exercise a network or physical CPU interconnect.

Run from the project root:

```sh
cmake -S . -B build/gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build/gcc --parallel 2
ctest --test-dir build/gcc --output-on-failure
cmake -S . -B build/clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug -DMPF_SANITIZERS=ON
cmake --build build/clang --parallel 2
ctest --test-dir build/clang --output-on-failure
```

Outstanding: Windows/MSVC, independent reviewer/holdout, concurrent/multi-host operation, authenticated physical transport, distributed memory consistency, RTL/formal properties, physical electrical and thermal compliance, hardware resource measurements, CGX1 adapter. The current tests are not substitutes for these. No formal publication or hardware release gate has been certified.

The session tests use a representative frame for single-bit corruption coverage, not all possible frames. Memory testing uses a separate array oracle; independent human review remains outstanding. No FPGA/RTL tooling is installed in the validation environment.

## December 25, 2026 integrated lifecycle candidate

The original v0.2.0 archive was retained unchanged. GCC 14.2.0 compiled the six existing suites and new `lifecycle_contract` using the same C++20 warning-as-error flags specified by CMake. All seven logical suites passed in optimized Release-equivalent and AddressSanitizer/UndefinedBehaviorSanitizer builds. LeakSanitizer could not inspect its traced process in this execution environment; the sanitizer rerun explicitly disabled leak detection only. No ASan/UBSan findings were observed in that rerun. CMake/CTest and an independent compiler were not available here, and their previous results do not certify this candidate.

The lifecycle suite independently verifies that one endpoint reset invalidates its session, removes only its incident messages, releases its owned memory, removes its foreign memory grants, and preserves another endpoint's memory and session. It verifies idempotent online state, empty memory on reallocation, monotonic generations, explicit reauthorization, invalid configuration and out-of-range endpoint behavior. The cross-fabric receiver test first failed against the existing implementation and passed after the binding guard was added. Existing fabric/memory/wire/session oracle suites were rerun unchanged except for the additional direct receiver binding regression.

Physical transport, Windows/MSVC, physical hardware and release approval remain open. Not a fabricated motherboard, RTL implementation, distributed CPU benchmark or native cache-coherent SMP result.
