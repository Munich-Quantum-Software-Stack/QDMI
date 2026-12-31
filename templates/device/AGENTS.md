# MY QDMI Device Agent Guide

This guide applies to the standalone device project. When editing the template
inside QDMI, follow QDMI's root `AGENTS.md` instead.

## Scope and design

- Follow the [contribution guide](.github/CONTRIBUTING.md). Preserve unrelated
  work. Keep reviews and audits read-only unless changes are requested. Complete
  authorized work through validation. If blocked, finish independent checks and
  report the gap.
- Trace a real caller through the Device Interface to the implementation and
  back, including failures. Fix the cause where the necessary information is
  available. Prefer existing QDMI types, status codes and C++20 facilities.
- After a substantial change, revisit the largest remaining cost or complexity.
  Test the strongest simpler alternative with a real caller. Continue within
  scope while a feasible check could materially change the decision.
- For performance claims, compare end-to-end cost and output quality against a
  baseline. Include an independent input and a case that could regress. Report
  conditions and variation.

## Device implementation

- Preserve the C ABI and `MY_` symbol prefix. Implement the
  [device](src/my_device.cpp) against the
  [pinned QDMI revision](cmake/ExternalDependencies.cmake). Catch C++ exceptions
  at the boundary and map failures to the documented status codes.
- Replace `QDMI_ERROR_NOTIMPLEMENTED` stubs as you implement the device. Use
  `QDMI_ERROR_NOTSUPPORTED` for unavailable optional features where the
  interface permits it. Advertise only supported capabilities. Return the
  configured `MY_QDMI_DEVICE_ID` for `QDMI_DEVICE_PROPERTY_ID`.
- Check handle lifetimes, size queries, short buffers and exact byte counts.
  Free jobs before their session. Copy program lists before returning and keep
  the old list intact if replacement fails. Include the final NUL for text and
  preserve every byte of binary programs. Return results by input index.
- A remote device may accept a job even if the response is lost. Never retry
  such a submission automatically. Where supported, retrieve jobs by ID without
  resubmitting. Do not assume that freeing a handle cancels the job.

## Build and test

Use CMake 3.28 or newer. Keep native and Python package builds separate.

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release -DBUILD_MY_QDMI_TESTS=ON
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --no-tests=error --output-on-failure
```

- The initial stubs cannot pass conformance. In the
  [fixture](test/test_my_device.cpp), initialize a local session for
  `qdmi::conformance::check_device`. Add focused tests for advertised
  capabilities, failures and result decoding. Use distinct programs to check
  batch ordering.

- If `test/checkpoints.cpp` exists, CMake runs four tutorial checkpoints in
  place of the regular device tests. After the tutorial, move that file aside
  and reconfigure to run the full suite.

- Keep `my.qdmi` imports and CLI commands offline. Run
  `uv run --locked --group test pytest test/python`. For packaging changes, run
  `uv build --wheel` and install the wheel in a clean environment. Verify the
  installed paths with these commands.

  ```sh
  my-qdmi --lib_path
  my-qdmi --include_dir
  my-qdmi --cmake_dir
  ```

- Run `uvx prek run -a`. Inspect formatter edits and the final diff. Rerun
  affected checks and report failures, skipped checks and remaining gaps.

## Live access and contributions

- Use local fixtures by default. Require explicit authorization for live
  services, including remote simulators. Confirm the target and spending limit
  before submitting work. Never print or commit credentials.
- Document behavior changes and preserve license notices. Obtain authorization
  before publishing. Disclose AI assistance in the PR and leave review
  attestations to humans.
