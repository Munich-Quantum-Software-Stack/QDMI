# QDMI Agent Guide

Follow the [contribution guide](docs/contributing.md) and
[AI usage policy](docs/ai_usage.md). Use the
[architecture guide](docs/rationale.md) to distinguish interface requirements
from provider and example choices.

## Scope and design

- Inspect the working tree and preserve unrelated changes. Keep reviews and
  audits read-only unless changes are requested. Complete authorized work
  through validation. If blocked, finish independent checks and report the gap.
- Trace a client call through the driver to a device and back, including
  failures. Fix the cause where the necessary information is available. Try
  existing types, status codes and queries before extending the interface.
- After a substantial change, revisit the largest remaining cost or complexity.
  Test the strongest simpler alternative with a real caller. Continue within
  scope while a feasible check could materially change the decision.
- For performance claims, compare end-to-end cost and output quality against a
  baseline. Include an independent input and a case that could regress. Report
  conditions and variation. Keep experiments outside the repository.

## Public interfaces

- Keep public headers in `include/qdmi/` C11-compatible. Drivers export the
  unprefixed [Client Interface](include/qdmi/client.h). Devices export the
  [Device Interface](include/qdmi/device.h) with a device-specific prefix. Never
  let C++ exceptions cross either boundary.
- Preserve [patch compatibility](docs/installation.md). Dynamic loaders first
  call `QDMI_driver_get_client_abi_version`. Require the same major and minor
  versions as `QDMI_CLIENT_ABI_VERSION`. Ignore patch differences. Resolve the
  full Client Interface before allocating a session. Check new enum values with
  older consumers. Never reuse values reserved for removed selectors.
- Use handles only with their originating driver. Free jobs before their session
  and unload the driver last. Distinguish unsupported properties from invalid
  arguments. Check size queries, short buffers and exact byte counts.
- Program setters copy the full list. A failed replacement leaves the original
  intact. Text contains exactly one NUL at the end. Preserve every byte of
  binary programs. Test with distinct programs and check results by input index
  regardless of execution order.

## Tests and generated devices

- Add or update tests for every code change. Cover API changes in `test/` and
  update affected consumers in `examples/`. Exercise observable behavior with
  independent expectations. Before pruning tests, identify the surviving
  assertion for each regression.
- Put shared Device Interface checks in `cmake/conformance/`. Use
  `qdmi_add_device_conformance_tests` with an [offline fixture](docs/testing.md)
  that owns an initialized session. Never submit jobs from this suite. Keep
  provider-specific capabilities, authentication, transport, execution and
  result decoding in provider tests.
- For template changes, edit `templates/device/`. Keep `MY`, `my_` and `my-`
  consistent with [the generator](cmake/GenerateTemplate.cmake). Use a fresh
  `TEMPLATE_PATH` to avoid overwriting edits. Build a
  [standalone device](docs/templates.md) with a different prefix. Run its tests
  with a working implementation and matching fixture. The generated stubs cannot
  pass conformance.
- Projects generated from Git pin the current commit. To test local changes, set
  `FETCHCONTENT_SOURCE_DIR_QDMI` to the QDMI checkout when configuring the
  generated project.
- For the [tutorial](docs/tutorial.md), reproduce the
  [four checkpoints](.github/workflows/reusable-template-ci.yml) with
  `TEMPLATE_PREFIX=MY`, `TEMPLATE_TEST_SUITE=ON` and
  `examples/tutorial/tutorial_device.cpp`.

## Build and validation

- Use CMake 3.28 or newer and C++20 for tests and examples. The first configure
  may fetch dependencies. Keep output under `build/`. Never edit build products
  or fetched sources.
- Run `cmake --preset release`, `cmake --build --preset release` and
  `ctest --preset release`. Use `-R DeviceConformance` to focus on the shared
  suite. See [presets](CMakePresets.json) for debug and coverage builds.
- For installation, export or CMake helper changes, run
  `cmake -P test/install.cmake` to test a relocated installation.
- Run `uvx prek run -a` after each batch of changes. Fix failures before
  submission. Inspect the final diff and status. Rerun affected checks after
  edits. Report local checks, hosted CI and remaining gaps separately.

## Documentation and contributions

- Follow LLVM style, `.clang-format` and `.clang-tidy`. Document public APIs at
  the declaration with Doxygen `@brief`, `@param` for each parameter and
  `@return` for non-void results. Preserve Apache-2.0 WITH LLVM-exception
  headers. Never expose, print, store or commit secrets.
- Explain current behavior and rationale without prompts or review history.
  Build the docs with `cmake -S . -B build/docs -DBUILD_QDMI_DOCS=ON` and
  `cmake --build build/docs --target qdmi-docs`.
- Document user-facing changes in `CHANGELOG.md` with the PR and all author
  links. Explain migrations for breaking changes in `UPGRADING.md`.
- Require explicit authorization for pushes, issues, PRs and comments. Follow
  the [PR template](.github/pull_request_template.md) and disclose AI
  assistance. Preserve human credit. Include
  `Assisted-by: [Model Name] via [Tool Name]` in AI-assisted commits. Never
  credit AI as a co-author.
- Start every agent-authored or agent-edited public text body with
  `🤖 *AI text below* 🤖` on its first line. Titles are exempt. Preserve
  human-authored text. Humans must review and understand AI-assisted work before
  submission. Leave review attestations to humans. Do not work on
  `good first issue` tasks or post unsolicited or repetitive comments.
