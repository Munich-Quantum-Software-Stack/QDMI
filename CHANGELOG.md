# Changelog

All notable changes to this project will be described in this document. The
format is based on a mixture of [Keep a Changelog] and [Common Changelog].

This project adheres to [Semantic Versioning], with the exception that minor
releases may include breaking changes. Particularly, QDMI device implementations
compiled against a particular version `1.x.y` of the QDMI headers are expected
to be compatible with QDMI drivers and, hence, QDMI clients compiled against any
patch release in the `1.x` series, but not necessarily with QDMI drivers and
clients compiled against a different minor or major version.

## [Unreleased]

### Added

- 📝 Include an `AGENTS.md` guide in generated device projects ([#646])
  ([\@burgholzer])
- ✨ Allow clients to request device status and queue length together with
  `QDMI_DEVICE_PROPERTY_STATUSSNAPSHOT` ([#644]) ([\@burgholzer])

### Fixed

- 🐛 Fix formatting and spelling checks for generated devices with custom
  prefixes ([#647]) ([\@burgholzer])

## [1.4.1] - 2026-12-18

_If you are upgrading: please see [`UPGRADING.md`](UPGRADING.md#141)._

### Added

- ✨ Allow jobs to use an existing provider reservation and query its ID
  ([#627]) ([\@burgholzer])
- ✅ Check that Quil programs include the terminating null byte in the device
  conformance suite ([#628]) ([\@burgholzer])
- ✨ Add `QDMI_PROGRAM_FORMAT_QUIL` for Quil programs ([#626]) ([\@stonea])
- ✨ Report support for arbitrary positive controls on individual gates ([#625])
  ([\@burgholzer])
- ✨ Add an optional provider backend selector for device sessions ([#624])
  ([\@marcelwa])
- ✨ Add an optional project ID for device sessions ([#623]) ([\@burgholzer])
- ✨ Add an optional device session timeout for individual transport requests
  ([#622]) ([\@burgholzer])
- ✨ Report full connectivity and operation applicability through standard QDMI
  properties ([#621]) ([\@burgholzer])
- ✨ Let devices report the parameter values they support for each operation
  ([#619]) ([\@burgholzer])
- 🧪 Add reusable offline conformance tests for device sessions, property
  queries and jobs. Run them in the C++ example and device template ([#591])
  ([\@marcelwa], [\@denialhaag], [\@burgholzer])
- ✨ Add optional per-job simulator seeds with readback and reproducible program
  batches ([#618]) ([\@burgholzer])

### Changed

- 📝 Show how to run a local job with MQT Core and build a QDMI device in four
  testable steps ([#629]) ([\@burgholzer])
- ⬆️ Update [munich-quantum-toolkit/workflows] to `v3.0.0` ([#620])
  ([\@denialhaag])
- 🔧 Require CMake 3.28 for QDMI and device projects generated from its
  template. Support CMake policies through 4.5 ([#591]) ([\@marcelwa],
  [\@denialhaag], [\@burgholzer])
- 📝 Define canonical ASCII symbols for length and duration units, and clarify
  how their prefixes combine with scale factors ([#593]) ([\@marcelwa])

### Fixed

- 🐛 Return `QDMI_ERROR_BADSTATE` when initializing an already initialized C++
  example device session ([#591]) ([\@marcelwa], [\@denialhaag], [\@burgholzer])
- 🐛 Export the `VERSION` property of the installed `qdmi::qdmi` CMake target
  ([#616]) ([\@burgholzer])

## [1.4.0] - 2026-10-11

_If you are upgrading: please see [`UPGRADING.md`](UPGRADING.md#140)._

### Added

- ✨ Provide a shared enum-range check for QDMI device and driver
  implementations ([#511]) ([\@burgholzer], [\@ystade])
- ✨ Define the existing Client Interface as a versioned, replaceable QDMI
  driver ABI ([#511]) ([\@burgholzer], [\@ystade])
- ✨ Add mandatory stable client-visible IDs for configured top-level devices
  ([#511]) ([\@burgholzer], [\@ystade])
- ✨ Add native Windows library loading to the example driver ([#511])
  ([\@burgholzer], [\@ystade])
- ✨ Add optional target-specific export control for device and client libraries
  ([#559]) ([\@marcelwa])
- ✨ Add ordered multi-program jobs with one aggregate lifecycle, indexed
  program and result queries, optional individual status queries, and three
  required Device Interface job functions ([#509]) ([\@ystade], [\@burgholzer])

### Changed

- 📝 Reorganize documentation around QDMI's international ecosystem, origins,
  maintenance, and integration roles. Add publication-backed adoption accounts,
  MQT Core's DDSIM device, public MQSS components, IBM and other hardware
  integrations, and implementation guides; fix navigation, API-index anchors,
  contributor links, and responsive layouts, and provide reproducible onboarding
  ([#575]) ([\@denialhaag], [\@burgholzer])
- 💥 Make Client session allocation the first stateful driver call and remove
  the example driver's separate initialization and shutdown functions ([#511])
  ([\@burgholzer], [\@ystade])
- 📝 Document installation and CMake consumption of the QDMI interface ([#538])
  ([\@marcelwa], [\@burgholzer])
- 🔧 Make CMake package version checks architecture-independent ([#538])
  ([\@burgholzer])
- 🔧 Leave compiler launchers and debug flags to CMake package consumers
  ([#538]) ([\@burgholzer])
- 💥 Add a program index to `QDMI_job_get_results` and
  `QDMI_device_job_get_results`, pass program formats by value, and use the
  atomic program-list setter for single-program jobs ([#509]) ([\@ystade],
  [\@burgholzer])
- 💥 Drop x86 macOS from QDMI's tested platforms ([#515]) ([\@denialhaag])
- ⬆️ Raise generated device projects' macOS deployment target to 13.3 ([#515])
  ([\@denialhaag])
- 💥 Require generated device projects to use Python 3.11 or newer ([#515])
  ([\@denialhaag])

### Fixed

- 🐛 Keep the example device job ready when result preparation fails instead of
  letting a C++ exception escape the Device Interface ([#576]) ([\@burgholzer])
- 🐛 Reject incorrectly sized shot-count values in the example device before
  reading them ([#576]) ([\@burgholzer])
- 🐛 Avoid exposing or leaking a client job when the example driver's device job
  creation fails ([#576]) ([\@burgholzer])
- 🐛 Allow the example driver to open one device library more than once with
  distinct stable IDs ([#511]) ([\@burgholzer], [\@ystade])
- 🐛 Release example-driver device libraries when the final session closes,
  before process-wide dependency teardown ([#511]) ([\@burgholzer], [\@ystade])
- 🐛 Allow the example driver to open devices without token authentication while
  propagating authentication errors ([#511]) ([\@burgholzer], [\@ystade])
- 🐛 Preserve timestamps of unchanged prefixed headers to avoid redundant builds
  ([#537]) ([\@burgholzer])

### Removed

- 💥 Replace the batch-job format, separate format and program job parameters,
  and the single-program `PROGRAM` property with ordered program lists and
  indexed getters, reserving the removed enum values ([#509]) ([\@ystade],
  [\@burgholzer])
- 💥 Remove the calibration program format. Providers can expose calibration
  submission through a separate function ([#551]) ([\@burgholzer])
- 💥 Remove the unused pulse-support device property and level type. Providers
  can expose pulse programming through a separate vendor interface ([#513])
  ([\@burgholzer])
- 💥 Remove the unused calibration advisory device property. Providers can
  expose proprietary calibration metadata with a custom property ([#512])
  ([\@burgholzer])

## [1.3.3] - 2026-08-19

_If you are upgrading: please see [`UPGRADING.md`](UPGRADING.md#133)._

### Added

- 🚸 Add support for retrieving existing jobs by their IDs ([#485])
  ([\@burgholzer])
- ✨ Add optional properties for querying a device's current queue length and a
  queued job's current queue position ([#486]) ([\@burgholzer])
- 👨‍💻 Add stable device IDs and symbol-prefix metadata to exported device targets
  and generated projects ([#475]) ([\@burgholzer])

## [1.3.2] - 2026-07-08

### Added

- 🚸 Add [CMake presets] to provide a standardized and reproducible way to
  configure builds ([#426]) ([\@denialhaag])

### Changed

- 📝 Move contribution guide to documentation ([#457]) ([\@denialhaag])
- 🔧 Set up `rumdl` for linting and formatting Markdown files ([#457])
  ([\@denialhaag])
- 🔧 Set up `ty` as a pre-commit hook ([#457]) ([\@denialhaag])
- ✨ Introduce new **device library** type `QDMI_Child_Device` intended to store
  core / processing-unit related data in a multicore architecture ([#456])
  ([\@kabu-planqc])
- ⬆️ Update [munich-quantum-toolkit/workflows] to version `v2.0.1` ([#426])
  ([\@denialhaag])

## [1.3.1] - 2026-05-21

### Added

- ✨ Add support for child devices to the QDMI device interface to enable
  multicore architectures ([#230]) ([\@ystade])
- ✨ Add support for batch jobs to the QDMI job interface ([#230]) ([\@ystade])

### Fixed

- 🐛 Fix Windows shared-library detection in the Python wrappers of the example
  and template device packages by resolving packaged libraries from `bin`
  instead of only `lib`/`lib64` ([#409]) ([\@marcelwa])

## [1.3.0] - 2026-04-21

_If you are upgrading: please see [`UPGRADING.md`](UPGRADING.md#130)._

### Added

- 👨‍💻 Add an option to disable installation instructions for QDMI (example and
  template) device ([#326]) ([\@ystade])

### Changed

- 🚸 Export _all_ device headers (incl. `constants.h`) as part of device
  implementations such that they do not need to link against the header-only
  QDMI library anymore ([#325], [#373]) ([\@ystade], [\@burgholzer])
- 🚸 Add a symbol-export header (`export.h`) for compiling devices with hidden
  symbol visibility ([#334], [#375], [#377]) ([\@burgholzer])
- 👨‍💻 Base the example device implementation on the device template ([#326])
  ([\@ystade], [\@burgholzer])

## [1.2.2] - 2026-04-20

_If you are upgrading: please see [`UPGRADING.md`](UPGRADING.md#122)._

### Added

- 👷 Add mergify configuration for easier backports and maintenance of release
  branches ([#355]) ([\@burgholzer])
- 🤖 Add policy for AI usage within the project ([#354]) ([\@burgholzer])

### Changed

- 🚸 Increase robustness of the QDMI device template (complete install
  instructions, uv caching, code cleanup) ([#333]) ([\@burgholzer])
- 📝 Improve contributing guidelines and documentation ([#354]) ([\@burgholzer])
- 📝 Improve documentation of the QDMI device template ([#354]) ([\@burgholzer])

### Fixed

- 🐛 Install CMake config files as part of the `qdmi_Development` component
  ([#371]) ([\@burgholzer])

## [1.2.1] - 2025-12-22

_If you are upgrading: please see [`UPGRADING.md`](UPGRADING.md#121)._

### Added

- 🚸 Provide compile definitions for inferring device and QDMI versions
  automatically ([#272]) ([\@burgholzer])

### Changed

- 🚸 Modernize QDMI device template (C++20, boilerplate docs, installation
  instructions, Python distribution, and more) ([#285]) ([\@burgholzer])
- ♻️ Update example libraries and test targets to C++20 ([#285])
  ([\@burgholzer])
- 🚸 Improve prefix handling by making the device target name flexible ([#274],
  [#275]) ([\@burgholzer])
- 👨‍💻 Turn off building QDMI documentation by default ([#269]) ([\@burgholzer])

### Fixed

- 🐛 Ensure devices can be instantiated from an installed version of QDMI
  ([#273]) ([\@burgholzer])
- 🐛 Fix target name mismatch for `qdmi_project_warnings` between source and
  installed version of QDMI ([#270]) ([\@burgholzer])

## [1.2.0] - 2025-12-01

_If you are upgrading: please see [`UPGRADING.md`](UPGRADING.md#120)._

### Added

- ✨ Add comprehensive properties to query neutral atom-based device
  characteristics and capabilities, including site coordinates, zone properties,
  module/submodule indices, interaction and blocking radii, idling fidelity, and
  shuttling speed ([#198], [#199], [#200], [#203], [#207], [#208], [#209],
  [#211]) ([\@ystade], [\@burgholzer])
- ✨ Add new program formats `QDMI_PROGRAM_FORMAT_QPY` (Qiskit QPY binary
  format) and `QDMI_PROGRAM_FORMAT_IQMJSON` (IQM JSON data transfer format) to
  the `QDMI_Program_Format` enum ([#234]) ([\@burgholzer])
- ✨ Add properties to query the device's duration unit and scale factor for
  proper interpretation of duration values ([#210]) ([\@ystade], [\@burgholzer])
- ✨ Add property to efficiently query the applicability of operations to
  specific sites ([#207]) ([\@ystade], [\@burgholzer])
- ✨ Add device property `QDMI_DEVICE_PROPERTY_SUPPORTEDPROGRAMFORMATS` for
  efficiently querying the device's supported program formats ([#252])
  ([\@burgholzer])
- ✨ Add device property `QDMI_DEVICE_PROPERTY_PULSESUPPORT` for querying
  pulse-level control support level ([#181]) ([\@mnfarooqi])
- 🚸 Add new functions `QDMI_job_query_property` and
  `QDMI_device_job_query_property` to support querying of job properties,
  including previously set parameter values ([#160]) ([\@ystade])
- 🚸 Add new authentication options (`AUTHFILE`, `AUTHURL`, `USERNAME`,
  `PASSWORD`) to `QDMI_SESSION_PARAMETER` and `QDMI_DEVICE_SESSION_PARAMETER`
  enums ([#160]) ([\@ystade], [\@burgholzer])
- 🚸 Add additional `QDMI_JOB_STATUS` enum values for improved job lifecycle
  management ([#160]) ([\@ystade])
- 📝 Add comprehensive changelog and upgrade guide documentation ([#160])
  ([\@ystade], [\@burgholzer])

### Changed

- 🚚 **Breaking**: Rename `QDMI_SITE_PROPERTY_ID` to `QDMI_SITE_PROPERTY_INDEX`
  for improved naming consistency ([#160]) ([\@ystade])
- ♻️ **Breaking**: Change types of duration-related properties from `double` to
  `int64_t` or `uint64_t`, representing values in device-specific units ([#210])
  ([\@ystade], [\@burgholzer])
- ♻️ **Breaking**: Add required `timeout` parameter (in seconds, 0 for
  indefinite) to `QDMI_device_job_wait` and `QDMI_job_wait` functions ([#160])
  ([\@burgholzer])
- 🚸 **Breaking**: Change order of `QDMI_SESSION_PARAMETER` and
  `QDMI_DEVICE_SESSION_PARAMETER` enum values due to new authentication options
  ([#160]) ([\@ystade], [\@burgholzer])
- 🚸 **Breaking**: Change order of `QDMI_JOB_STATUS` enum values to better
  reflect the job lifecycle ([#160]) ([\@ystade])
- 📦 **Breaking**: Raise minimum required CMake version to 3.24 ([#250])
  ([\@burgholzer])
- 🔧 Improve library installation setup and header management for better
  downstream integration ([#228]) ([\@burgholzer])
- 🔧 Set C++ standard on a per-target basis rather than globally ([#165])
  ([\@ystade])

### Fixed

- 🐛 Fix incorrect definitions of `QDMI_Site` and `QDMI_Operation` in device
  template ([#169]) ([\@ystade])
- 🐛 Add missing `qdmi_project_warnings` target to CMake export configuration
  ([#214]) ([\@ystade])
- 🐛 Fix bug in example tool causing incorrect behavior ([#218]) ([\@rainij])
- 📝 Re-enable FetchContent for Doxygen and build documentation by default
  ([#250]) ([\@burgholzer])
- ✏️ Fix typo in error constant naming: `QDMI_ERROR_NOTIMPLEMENTED` ([#195])
  ([\@burgholzer])

### Removed

- 🔥 Remove C language example device implementation (C++ implementation
  remains) ([#165]) ([\@ystade])

## [1.1.0] - 2025-01-10

_📚 Refer to the
[GitHub Release Notes](https://github.com/Munich-Quantum-Software-Stack/QDMI/releases)
for previous changelogs._

<!-- Version links -->

[unreleased]: https://github.com/Munich-Quantum-Software-Stack/QDMI/compare/v1.4.1...HEAD
[1.4.1]: https://github.com/Munich-Quantum-Software-Stack/QDMI/releases/tag/v1.4.1
[1.4.0]: https://github.com/Munich-Quantum-Software-Stack/QDMI/releases/tag/v1.4.0
[1.3.3]: https://github.com/Munich-Quantum-Software-Stack/QDMI/releases/tag/v1.3.3
[1.3.2]: https://github.com/Munich-Quantum-Software-Stack/QDMI/releases/tag/v1.3.2
[1.3.1]: https://github.com/Munich-Quantum-Software-Stack/QDMI/releases/tag/v1.3.1
[1.3.0]: https://github.com/Munich-Quantum-Software-Stack/QDMI/releases/tag/v1.3.0
[1.2.2]: https://github.com/Munich-Quantum-Software-Stack/QDMI/releases/tag/v1.2.2
[1.2.1]: https://github.com/Munich-Quantum-Software-Stack/QDMI/releases/tag/v1.2.1
[1.2.0]: https://github.com/Munich-Quantum-Software-Stack/QDMI/releases/tag/v1.2.0
[1.1.0]: https://github.com/Munich-Quantum-Software-Stack/QDMI/releases/tag/v1.1.0

<!-- PR links (sorted by PR number in descending order) -->

[#647]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/647
[#646]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/646
[#644]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/644
[#629]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/629
[#628]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/628
[#627]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/627
[#626]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/626
[#625]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/625
[#624]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/624
[#623]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/623
[#622]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/622
[#621]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/621
[#620]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/620
[#619]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/619
[#618]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/618
[#616]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/616
[#593]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/593
[#591]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/591
[#576]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/576
[#575]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/575
[#559]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/559
[#551]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/551
[#538]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/538
[#537]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/537
[#515]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/515
[#513]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/513
[#512]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/512
[#511]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/511
[#509]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/509
[#486]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/486
[#485]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/485
[#475]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/475
[#457]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/457
[#456]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/456
[#426]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/426
[#409]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/409
[#377]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/377
[#375]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/375
[#373]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/373
[#371]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/371
[#355]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/355
[#354]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/354
[#334]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/334
[#333]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/333
[#326]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/326
[#325]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/325
[#285]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/285
[#275]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/275
[#274]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/274
[#273]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/273
[#272]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/272
[#270]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/270
[#269]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/269
[#252]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/252
[#250]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/250
[#234]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/234
[#230]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/230
[#228]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/228
[#218]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/218
[#214]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/214
[#211]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/211
[#210]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/210
[#209]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/209
[#208]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/208
[#207]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/207
[#203]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/203
[#200]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/200
[#199]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/199
[#198]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/198
[#195]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/195
[#181]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/181
[#169]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/169
[#165]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/165
[#160]: https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/160

<!-- Contributors -->

[\@burgholzer]: https://github.com/burgholzer
[\@ystade]: https://github.com/ystade
[\@mnfarooqi]: https://github.com/mnfarooqi
[\@rainij]: https://github.com/rainij
[\@marcelwa]: https://github.com/marcelwa
[\@denialhaag]: https://github.com/denialhaag
[\@kabu-planqc]: https://github.com/kabu-planqc
[\@stonea]: https://github.com/stonea

<!-- General links -->

[Keep a Changelog]: https://keepachangelog.com/en/1.1.0/
[Common Changelog]: https://common-changelog.org
[Semantic Versioning]: https://semver.org/spec/v2.0.0.html
[CMake presets]: https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html
[munich-quantum-toolkit/workflows]: https://github.com/munich-quantum-toolkit/workflows
