# Testing a device implementation

QDMI supplies GoogleTest assertions for the C Device Interface. Run them on an
initialized session in your existing offline fixture. The fixture controls the
device configuration, credentials, and transport and owns the session.

## Add the suite to a test

With CMake 3.28 or later, use QDMI from a source checkout or an installation
that provides `qdmi_add_device_conformance_tests`. Link your test executable to
the implementation and supply GoogleTest as usual. The second argument is the
device's C symbol prefix.

```cmake
find_package(qdmi 1.4.1 CONFIG REQUIRED)
find_package(GTest CONFIG REQUIRED)
add_executable(device_tests test_device.cpp)
target_link_libraries(device_tests PRIVATE my-device GTest::gtest_main)
qdmi_add_device_conformance_tests(device_tests MY)

enable_testing()
include(GoogleTest)
gtest_discover_tests(device_tests)
```

The helper compiles the checks as C++20 and provides a header under the same
lowercase prefix as the device headers. Add one case to the fixture that already
prepares your session.

```cpp
#include "my_qdmi/conformance.hpp"

TEST_F(DeviceTest, DeviceConformance) {
  qdmi::conformance::check_device(session, QDMI_PROGRAM_FORMAT_QASM2,
                                  "OPENQASM 2.0;\nqreg q[1];\n");
}
```

Use a program that your fixture accepts with the default job parameters. The
suite checks ownership and readback without submitting a job. An optional fourth
argument supplies a second program in the same format to check batch ordering.
Pass the full byte range for a binary format and include the final NUL for a
text format. A string literal includes that NUL when passed directly. A fixture
without a suitable program, including a read-only fixture, can call
`check_device(session)`.

If the job accepts a reservation ID, supply a valid ID including its terminating
NUL as the fifth argument, for example
`check_device(session, format, program, {}, id)`. Choose an ID distinct from any
session default so the test can detect an ignored override. Without a sample
program, the suite checks support and reads the reservation property without
setting an ID.

Run `ctest --test-dir build -R DeviceConformance --output-on-failure` to select
this case. The default [device template](templates.md) includes it.

## What the checks cover

- **Sessions and jobs.** The suite allocates a second session to check calls
  before initialization. It checks invalid handles, parameters, repeated
  initialization, and the initial status, properties and result access of a
  newly created job. Checks include job retrieval argument errors, reserved
  selectors and shot-count readback when supported.
- **Program configuration.** With a sample, the suite checks support probes,
  byte ownership, indexed readback, advertised format, and preservation of the
  configured list after a malformed replacement. Devices that accept a pair also
  exercise indexed batch readback and replacement by a single program. These
  checks run before execution.
- **Property queries.** Each standard device, site and operation property is
  probed for support. Devices must supply a nonempty name, device version and
  QDMI library version. Supported properties are read into exact and oversized
  typed buffers, with and without a returned size. Checks cover short buffers,
  empty lists, scalar and array sizes, strings with exactly one NUL at the end,
  valid handles and enum values. The harness limits each property to 64 MiB.
- **Relationships.** Checks include unique site indices and complete coordinate
  triples, coupling pairs, operation loci and zone membership, and canonical
  units for physical values. The suite also queries duration and fidelity on
  advertised local site tuples.

Use stable metadata in the fixture so each retrieval fits its size probe.
Optional properties may be unsupported, including on a subset of sites or
operations. Keep device-specific expectations for advertised capabilities, exact
metadata and calibration values, authentication, transport, job submission, and
result decoding in the provider's own tests.
