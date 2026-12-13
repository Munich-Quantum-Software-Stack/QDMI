# Upgrade Guide

This document describes breaking changes and provides guidance for upgrading
between versions. For a complete list of changes, including minor and patch
releases, please refer to the
[changelog](CHANGELOG.md).

<!-- Doxygen's heading IDs are global; distinguish CHANGELOG's Unreleased section. -->
<!-- rumdl-disable-next-line MD033 -->
<a id="upgrading-unreleased"></a>

## [Unreleased]

QDMI 1.4.1 is ABI-compatible with drivers and devices built against QDMI 1.4.0.

### Program versions and features

Continue to discover formats with `QDMI_DEVICE_PROPERTY_SUPPORTEDPROGRAMFORMATS`
and pass the selected `QDMI_Program_Format` to `QDMI_job_set_programs`. The
optional `QDMI_DEVICE_PROPERTY_PROGRAMCAPABILITIES` query returns an array of
`QDMI_Program_Capability` records. Group them by format in any order.

For example, a device can accept both OpenQASM 3.0 and 3.1 with the same loop
limit while allowing longer loops through Adaptive QIR.

```c
const QDMI_Program_Capability capabilities[] = {
    {QDMI_PROGRAM_FORMAT_QASM3, QDMI_PROGRAM_CAPABILITY_VERSION,
     QDMI_PROGRAM_CONSTRAINT_NONE, QDMI_MAKE_VERSION(3, 0, 0)},
    {QDMI_PROGRAM_FORMAT_QASM3, QDMI_PROGRAM_CAPABILITY_VERSION,
     QDMI_PROGRAM_CONSTRAINT_NONE, QDMI_MAKE_VERSION(3, 1, 0)},
    {QDMI_PROGRAM_FORMAT_QASM3, QDMI_PROGRAM_CAPABILITY_COUNTEDITERATION,
     QDMI_PROGRAM_CONSTRAINT_MAXITERATIONCOUNT, 4},
    {QDMI_PROGRAM_FORMAT_QIRADAPTIVESTRING, QDMI_PROGRAM_CAPABILITY_COUNTEDITERATION,
     QDMI_PROGRAM_CONSTRAINT_MAXITERATIONCOUNT, 16},
};
```

Choose an exact version the exporter and device both support. If the reported
versions have no overlap, try another format or fail before submission. Missing
version entries leave version support unspecified beyond the format definition.
In the example, the client must establish QIR version compatibility separately.
An eight-iteration loop fits the QIR limit. For either OpenQASM version, lower
the loop or reject the program.

A version list alone leaves optional features unknown. An explicit
`QDMI_PROGRAM_CAPABILITY_NOFEATURES` record guarantees only the baseline. Apply
all reported constraints on a feature together. If any constraint is unknown,
the client cannot rely on that feature.

Treat `QDMI_ERROR_NOTSUPPORTED` as unavailable metadata. Older implementations
can also return `QDMI_ERROR_INVALIDARGUMENT` on an otherwise valid size query
for this new property. Propagate read errors and reject malformed reports.

### CMake 3.28

Building QDMI, the example device, or a generated device project requires CMake
3.28 or newer. Update your build environment before configuring.

### Full connectivity and operation applicability

Query `QDMI_DEVICE_PROPERTY_ISFULLYCONNECTED` before reading the coupling map
and `QDMI_OPERATION_PROPERTY_ISAPPLICABLEEVERYWHERE` before reading a local
operation's site tuples. A `true` result lets clients use all pairs or all
placements at each arity the operation supports. A global phase has one empty
placement. For a variable-arity operation, determine the supported arities
separately. For `false` or `QDMI_ERROR_NOTSUPPORTED`, query the corresponding
list when needed. If neither query supplies the information, connectivity or
operation applicability remains unknown. QDMI 1.4.0 and earlier implementations
may reject the new identifiers with `QDMI_ERROR_INVALIDARGUMENT` on an otherwise
valid size query.

### Controlled operations

Query `QDMI_OPERATION_PROPERTY_SUPPORTSARBITRARYCONTROLS` before using a gate
with additional positive controls. Only a successful `true` result guarantees
the entire family. QDMI 1.4.0 and earlier drivers and devices may reject the new
property identifier with `QDMI_ERROR_INVALIDARGUMENT` on an otherwise valid size
query. In that case, use the operations the device explicitly advertises.

### Operation parameter domains

Query `QDMI_OPERATION_PROPERTY_PARAMETERDOMAIN` to find the parameter values a
device supports for an operation. If the property returns
`QDMI_ERROR_NOTSUPPORTED`, treat the operation's numeric parameters as
unrestricted. QDMI 1.4.0 and earlier drivers and devices may reject the new
identifier with `QDMI_ERROR_INVALIDARGUMENT` on an otherwise valid size query.

### Optional simulator seeds

Clients can set `QDMI_JOB_PARAMETER_SEED` and read the supplied base seed from
`QDMI_JOB_PROPERTY_SEED`. The corresponding Device Interface identifiers are
`QDMI_DEVICE_JOB_PARAMETER_SEED` and `QDMI_DEVICE_JOB_PROPERTY_SEED`. Drivers
and devices built against QDMI 1.4.0 may return `QDMI_ERROR_INVALIDARGUMENT` for
these identifiers.

### Quil programs

A device built with QDMI 1.4.1 may advertise `QDMI_PROGRAM_FORMAT_QUIL` in
`QDMI_DEVICE_PROPERTY_SUPPORTEDPROGRAMFORMATS`. Clients built with earlier
headers may receive an unfamiliar value in that list. Clients that expose
program formats through a language binding should update the binding before
querying devices that advertise Quil.

### Canonical length and duration unit strings

`QDMI_DEVICE_PROPERTY_LENGTHUNIT` and `QDMI_DEVICE_PROPERTY_DURATIONUNIT` now
explicitly require the case-sensitive ASCII symbols listed in their API
documentation. Each list covers the base unit (`m` or `s`) and every SI prefix,
using `u` for micro. Devices returning full names, Unicode micro prefixes, or
other aliases must return the corresponding listed symbol instead. Existing
outputs such as `mm`, `um`, `nm`, `ms`, `us`, and `ns` remain valid.

Changing only a spelling preserves the raw values and scale factor. Changing the
unit's magnitude requires adjusting the raw values or scale factor to preserve
the physical quantity. The scale factor still multiplies the raw value in the
reported unit: raw `5`, scale factor `2`, and unit `ns` represent `10 ns`.

## [1.4.0]

### CMake consumption

Installed QDMI packages no longer select a compiler cache or add `-g` to
consuming targets. Configure caching with `CMAKE_C_COMPILER_LAUNCHER` and
`CMAKE_CXX_COMPILER_LAUNCHER`, and select `Debug` or `RelWithDebInfo` when debug
information is needed.

### Replaceable QDMI drivers and stable device IDs

QDMI 1.4 defines a stable ABI for replaceable QDMI driver libraries. Export
every function declared in `qdmi/client.h` with `QDMI_DRIVER_EXPORT`. Define
`QDMI_driver_EXPORTS` while building the driver. A loader first resolves and
calls `QDMI_driver_get_client_abi_version`. It then resolves the complete Client
Interface before it allocates a session. The returned ABI is compatible if and
only if its packed major and minor fields equal those of
`QDMI_CLIENT_ABI_VERSION`. Ignore the patch field when checking compatibility. A
different major or minor field is incompatible. QDMI 1.4 defines
`QDMI_CLIENT_ABI_VERSION` as 1.4.0 in `qdmi/client.h`. This check only covers
applications and drivers. A driver may support device libraries built against
several QDMI minor releases; it decides which Device Interface revisions it can
load.

The ABI version query does not initialize the driver. `QDMI_session_alloc` is
the first Client call that may establish driver state. A driver may set up its
backend then or attach to an already running service. The call sets its output
to `NULL` before work that can fail and leaves no partial session on failure.
Clients can retry a failed allocation. The example driver no longer exposes
`QDMI_driver_init` or `QDMI_driver_shutdown`.

A process uses one Client implementation and can allocate many sessions. Each
initialized session exposes an immutable authorized device catalog. Device,
site, operation, and job handles belong to that session. Free all jobs before
freeing the session. Freeing the session invalidates every remaining descendant
handle.

`QDMI_DEVICE_PROPERTY_ID` is appended as value 18. It is mandatory through the
Client Interface for configured top-level devices and optional through the
Device Interface. A driver supplies the configured value when a device returns
`QDMI_ERROR_NOTSUPPORTED`. Child-device IDs remain optional: drivers forward a
device-reported ID when available and may otherwise return
`QDMI_ERROR_NOTSUPPORTED`, without generating child IDs. The ID is a nonempty,
opaque string. It is unique within an initialized session, immutable for one
device handle, and stable across equivalent sessions and process restarts while
the same logical resource exists. When saving an ID, also record which driver
and configuration provide it. Do not use a display name, endpoint, pointer,
credential, library version, or symbol prefix as the stable ID. The
`QDMI_DEVICE_ID` CMake target property supplies a default stable ID that a
driver can override in configuration.

The example driver configuration now gives each device a stable ID in a third
column:

```text
/path/to/libdevice.so PREFIX deployment.device-id
```

The example driver now accepts multiple entries for one library and prefix when
their stable IDs differ. It initializes the library once and opens a separate
device session for each entry. Duplicate IDs still make the configuration
invalid.

### macOS support

QDMI no longer tests x86 macOS. Generated device projects now target macOS 13.3
or newer. Use Apple silicon with macOS 13.3 or newer.

### Python support

Generated QDMI device projects now require Python 3.11 or newer and use Python
3.11 as their stable ABI baseline. Existing generated projects should update
their Python metadata and wheel configuration when adopting these changes.

### Removed interfaces

The numeric values of remaining enumeration members are unchanged. Removed
values remain reserved and return `QDMI_ERROR_NOTSUPPORTED`. Existing binaries
can continue using supported values; source code referring to removed names must
be updated when rebuilding against QDMI 1.4.

#### Calibration advisory

The unused `QDMI_DEVICE_PROPERTY_NEEDSCALIBRATION` property is removed.
Providers can expose proprietary calibration readiness through a custom
property, e.g., `QDMI_DEVICE_PROPERTY_CUSTOM1`. `QDMI_DEVICE_STATUS_CALIBRATION`
remains available. The removed property's numeric value (8) remains reserved.

#### Pulse metadata

The unused `QDMI_DEVICE_PROPERTY_PULSESUPPORT` property and
`QDMI_Device_Pulse_Support_Level` type are removed. QDMI does not define a
pulse-programming interface. Providers can expose pulse programming through
custom program formats or a separate vendor interface. The removed property's
numeric value (9) remains reserved.

#### Calibration submission

The `QDMI_PROGRAM_FORMAT_CALIBRATION` program format is removed. Use a
provider-specific function to submit calibration jobs, if the provider offers
one. Its numeric value (6) remains reserved. `QDMI_DEVICE_STATUS_CALIBRATION`
remains available to report device status.

### Multi-program jobs

Use `QDMI_job_set_programs` (or `QDMI_device_job_set_programs`) for one program
or an ordered list with a common format and shot count per program. The
`PROGRAMFORMAT` and `PROGRAM` job parameters, `PROGRAM` job properties, and
`QDMI_PROGRAM_FORMAT_BATCHJOB` are removed. Their numeric values (parameters 0
and 1, property 2, and format 9) remain reserved and return
`QDMI_ERROR_NOTSUPPORTED`. The numeric values of remaining members are
unchanged.

Pass the format by value. The setter copies the complete list atomically. Failed
setters leave the previous format and programs unchanged; successful calls
replace both. A support check passes a nonzero count and `programs == NULL`,
checking that format and cardinality with the configured parameters without
changing the job. Text includes exactly one trailing `\0`; binary programs are
copied intact.

`PROGRAMSNUM` reports the count once programs are set, or `QDMI_ERROR_BADSTATE`
before that. Both result functions now take a zero-based program index
immediately after the job handle; use zero for a single program. The optional
indexed `QDMI_job_get_program_status` and `QDMI_device_job_get_program_status`
functions report individual outcomes. Successful results remain available if
other programs fail or are canceled. An aggregate terminal status means all
programs have stopped.

Use `QDMI_job_get_program` or `QDMI_device_job_get_program` with a zero-based
index to retrieve the original bytes. Query the required size with a null data
pointer. Retrieved remote jobs may return `QDMI_ERROR_NOTSUPPORTED` if the
device or driver cannot recover the original program bytes.

Retrieval by ID must restore the program count and input-to-result mapping.
Queries for an unavailable original format or program bytes may return
`QDMI_ERROR_NOTSUPPORTED` without preventing job retrieval. A device or driver
without native list support can return `QDMI_ERROR_NOTSUPPORTED` from the
setter; applications can then submit separate single-program jobs.

Device libraries must export `QDMI_device_job_set_programs`,
`QDMI_device_job_get_program`, and `QDMI_device_job_get_program_status`; drivers
must export `QDMI_job_set_programs`, `QDMI_job_get_program`, and
`QDMI_job_get_program_status`. Rebuild clients, drivers, and devices against the
updated signatures.

## [1.3.3]

### Retrieving existing jobs by ID

Jobs can now be retrieved by their ID via the new functions
`QDMI_session_retrieve_job_by_id` (client interface) and
`QDMI_device_session_retrieve_device_job_by_id` (device interface). The ID is
the one reported by `QDMI_JOB_PROPERTY_ID` and `QDMI_DEVICE_JOB_PROPERTY_ID`,
respectively.

A retrieved job can be queried, waited for, cancelled, and used to fetch
results, but its parameters cannot be set and it cannot be submitted again.
Devices that do not support this must return `QDMI_ERROR_NOTSUPPORTED`.

### Optional queue properties

Two optional properties have been added:

- `QDMI_DEVICE_PROPERTY_QUEUELENGTH` reports the number of jobs waiting for a
  device, excluding the jobs that are currently executing.
- `QDMI_DEVICE_JOB_PROPERTY_QUEUEPOSITION` and `QDMI_JOB_PROPERTY_QUEUEPOSITION`
  report the number of jobs ahead of a queued job. Querying them must refresh
  the job's status and position, and must return `QDMI_ERROR_BADSTATE` if the
  job is not queued.

Both are optional; implementations that cannot provide a trustworthy value
return `QDMI_ERROR_NOTSUPPORTED`.

### Stable device IDs and symbol prefixes exported from device targets

Device targets can now publish their stable ID and symbol prefix via the new
`configure_qdmi_device_target` CMake function, which sets and exports the
`QDMI_DEVICE_ID` and `QDMI_DEVICE_PREFIX` target properties.

```cmake
configure_qdmi_device_target(TARGET my_device ID "my.default" PREFIX "MY")
```

Newly generated projects use this by default and expose an overridable
`<PREFIX>_QDMI_DEVICE_ID` cache variable that defaults to
`<lowercase-prefix>.default`. Existing device implementations can adopt it by
calling the function for their device target. Once distributed, the ID should
remain stable so that applications can keep referring to the same device.

## [1.3.2]

### Child device representations in a multicore architecture

The type used to represent core / processing-unit related information has been
changed. A new device library implementation specific opaque pointer type named
`QDMI_Child_Device` has been introduced for the
`QDMI_DEVICE_PROPERTY_CHILDDEVICES` data queried via the
_device_query_interface_.

- Authors of a multicore device library must change the internal type used to
  represent child devices accordingly.
- Authors of a driver library are now free to implement the client related type
  `QDMI_Device` without device library related constraints.

### CMake presets

[CMake presets] have been added to provide a standardized and reproducible way
to configure builds across different platforms. These presets are also used in
our CI.

On Unix systems, the `debug`, `release`, and `coverage` presets can be used to
configure, build, and test QDMI.

```console
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Additionally, the `lint` preset can be used to configure and build QDMI in
preparation for a `clang-tidy` run.

## [1.3.1]

### Support for multicore architectures

This release adds three new properties and parameters to the interface to enable
support for multicore architectures:

- **`QDMI_DEVICE_PROPERTY_CHILDDEVICES`**: A device property that allows clients
  to query the child devices (cores, processing units, etc.) of a top-level
  device. This enables clients to retrieve relevant information about each child
  device, such as its status and fidelity data.
- **`QDMI_DEVICE_SESSION_PARAMETER_CHILDDEVICE`**: A session parameter that
  allows clients to specify the child device to use when creating a session.
  This ensures correct handling of the child device handle in the QDMI driver.
- **`QDMI_PROGRAM_FORMAT_BATCHJOB`**: A new program format that allows clients
  to submit a batch job that combines multiple jobs for different child devices
  into a single batch via the top-level device. This enables the top-level
  device to manage and synchronize job execution across all child devices.

The respective changes are additive and non-breaking, but device implementations
that want to support multicore architectures will need to implement the new
properties and parameters.

## [1.3.0]

### No need to link devices against the QDMI header-only library

As of this release, the QDMI header-only library is no longer required to be
linked into QDMI device implementations. Instead, each QDMI device now bundles
all necessary headers in its own include directory. This allows distributing any
QDMI device implementation in a truly standalone manner. You can remove the
`qdmi::qdmi` target from the CMake configuration of your device implementation.

To properly resolve the imports, you will need to adjust the header includes in
your device implementation. Any include of the form

```c++
#include <qdmi/constants.h>
```

must be replaced with

```c++
#include <my_qdmi/constants.h>
```

where `my` is the prefix of your device implementation.

### New header for managing exported symbols of device implementations

Device implementations may now be compiled with hidden symbol visibility, which
is a common best practice for C++ libraries to reduce symbol clashes and improve
load times. In practice, this means that only symbols explicitly marked for
export are accessible from outside the device library.

The header `my_qdmi/export.h` (where `my` is your device prefix) provides the
export macro `MY_QDMI_EXPORT`. Use this header to control, which symbols are
part of your public API.

All QDMI interface functions are already marked for export in
`my_qdmi/device.h`. You only need to add `MY_QDMI_EXPORT` manually for
additional custom public functions.

To enable this behavior, add the following CMake code to your device target's
configuration:

```cmake
target_compile_definitions(${QDMI_TARGET_NAME} PRIVATE MY_QDMI_device_EXPORTS)
set_target_properties(${QDMI_TARGET_NAME} PROPERTIES
                      C_VISIBILITY_PRESET hidden
                      CXX_VISIBILITY_PRESET hidden
                      VISIBILITY_INLINES_HIDDEN 1)
```

where `MY` is your device prefix.

## [1.2.2]

### Updated QDMI device template

The QDMI device template has been updated to be compatible with the latest
version of the QDMI specification and to include several improvements. Most
importantly, as described above, the device implementation no longer needs to
link against the QDMI header-only library and is now built with hidden symbol
visibility by default.

Beyond that, the template has been extended to include:

- More precise licensing information
- A default `cache-keys` setup for `uv` to enable automatic rebuilds
- A more user-friendly CLI with exclusive groups for the CLI options
- More default cibuildwheel configuration for broad macOS compatibility and
  Windows wheel repairs
- Symbol exports on Windows to ensure the device DLL exposes all symbols
- Fixes for the installation instructions so that component-based installation
  works correctly
- Fixes for running tests on Windows
- Easier coverage collection configuration via the new
  `qdmi::qdmi_coverage_flags` target

## [1.2.1]

### Fix for using Installed Version of QDMI

In order to avoid a mismatch in the target name for the `qdmi_project_warnings`
target between the source and installed versions of QDMI, the target alias has
been adjusted. If your project relies on `qdmi::project_warnings`, you need to
change it to `qdmi::qdmi_project_warnings`. More rationale is available in
[the PR description](https://github.com/Munich-Quantum-Software-Stack/QDMI/pull/270).

### Changes to Prefix Handling

The CMake functionality for handling the prefixing of QDMI devices was
refactored to improve the usability and flexibility. Particularly, the
`generate_device_defs_executable` CMake function has been changed to allow the
optional specification of the QDMI device target to link via a `TARGET` keyword
argument. Example usage:

```cmake
generate_device_defs_executable("my_prefix" TARGET my_device)
```

This change is expected to be fully backwards compatible.

### Updated QDMI device template

The QDMI device template has been significantly updated to be more useful and
provide a fully fletched starting point for new devices. This includes updating
the existing template code with the latest best practices, including updating
the CMake version range to 3.24-4.2 and using C++20 features.

In addition to these basic changes, the template has been extended to include:

- installation instructions for the device library
- boilerplate documentation infrastructure
- a thin Python wrapper for distributing the device implementation
- linter and formatter configuration
- automatic license header generation
- and more.

The corresponding documentation has been updated to reflect these changes.

In addition, the template instantiation workflow has changed: the template files
are no longer written as a side effect of the CMake configure step. Instead,
configuration only defines the prefix and output path, and the actual file
generation happens when the explicit build target `qdmi-template` is invoked
(use `qdmi-template-clean` to overwrite an existing output directory).

## [1.2.0]

Version 1.2.0 introduces several breaking changes, primarily related to type
system improvements, duration/length unit handling, and API enhancements for
neutral atom devices. Please review all sections carefully when upgrading.

### New Program Formats (Non-Breaking)

Two new program formats were added to the `QDMI_Program_Format` enum to support
additional quantum programming frameworks:

- **`QDMI_PROGRAM_FORMAT_QPY`**: Binary representation of a Qiskit
  `QuantumCircuit` using the QPY format
- **`QDMI_PROGRAM_FORMAT_IQMJSON`**: IQM's proprietary data transfer format
  serialized as JSON

These additions are backward-compatible and do not require changes to existing
code.

### Units for Length and Duration (Breaking Change)

**Breaking Change**: Length and duration properties now use integer types
(`int64_t` or `uint64_t`) instead of `double`, and represent values in
device-specific units rather than standard SI units.

#### What Changed

- All duration-related properties now return integer values in device-specific
  units
- All length-related properties now return integer values in device-specific
  units
- The raw integer values must be interpreted using unit metadata provided by the
  device

#### Required Changes for Device Implementations

Device implementations **must** now provide the following properties to define
their unit system:

- **`QDMI_DEVICE_PROPERTY_LENGTHUNIT`**: String describing the length unit
  (e.g., "m", "μm", "nm")
- **`QDMI_DEVICE_PROPERTY_DURATIONUNIT`**: String describing the duration unit
  (e.g., "s", "ms", "ns")
- **`QDMI_DEVICE_PROPERTY_LENGTHSCALEFACTOR`**: Multiplier to apply to apply to
  raw length values to convert to the device's length unit
- **`QDMI_DEVICE_PROPERTY_DURATIONSCALEFACTOR`**: Multiplier to apply to raw
  duration values to convert to the device's duration unit

#### Migration Example

**Before (v1.1.0):**

```c
double t1;
QDMI_device_query_site_property(
      device, site, QDMI_SITE_PROPERTY_T1, sizeof(double), &t1, nullptr);
// T1 time in us
```

**After (v1.2.0):**

```c
uint64_t t1 = 0;
QDMI_device_query_site_property(
  device, site, QDMI_SITE_PROPERTY_T1, sizeof(uint64_t), &t1, nullptr);

double scale_factor = 0.0;
QDMI_device_query_device_property(
  device, QDMI_DEVICE_PROPERTY_DURATIONSCALEFACTOR, sizeof(double),
  &scale_factor, nullptr);

// T1 time in device duration units
double t1_in_device_units = static_cast<double>(t1) * scale_factor;
```

To get the device's duration unit, use the `QDMI_DEVICE_PROPERTY_DURATIONUNIT`
property.

```c++
size_t size = 0;
QDMI_device_query_device_property(
  device, QDMI_DEVICE_PROPERTY_DURATIONUNIT, 0, nullptr, &size);
std::string unit(size - 1, '\0');
QDMI_device_query_device_property(
  device, QDMI_DEVICE_PROPERTY_DURATIONUNIT, size, unit.data(),
  nullptr);
```

### Property Naming and New Properties (Partially Breaking)

#### Breaking Change: Property Rename

- **`QDMI_SITE_PROPERTY_ID`** has been renamed to **`QDMI_SITE_PROPERTY_INDEX`**
  for improved naming consistency

**Migration:** Replace all occurrences of `QDMI_SITE_PROPERTY_ID` with
`QDMI_SITE_PROPERTY_INDEX` in your codebase.

#### New Properties (Non-Breaking)

- **`QDMI_OPERATION_PROPERTY_SITES`**: Returns the list of sites to which an
  operation applies
- **`QDMI_DEVICE_PROPERTY_SUPPORTEDPROGRAMFORMATS`**: Returns the list of
  supported program formats for the device. Devices are highly encouraged to
  implement support for this property.
- **`QDMI_DEVICE_PROPERTY_PULSESUPPORT`**: Returns the degree of pulse-level
  control support using the `QDMI_Device_Pulse_Support_Level` enum
  - Devices without pulse support should return
    `QDMI_DEVICE_PULSE_SUPPORT_LEVEL_NONE`
  - Other levels include `LEVEL_SITE`, `LEVEL_CHANNEL`, and
    `LEVEL_SITEANDCHANNEL`

### Neutral Atom Device Properties (Non-Breaking)

Version 1.2.0 adds comprehensive support for neutral atom quantum computing
platforms through a set of new device, site, and operation properties. These
additions are non-breaking and optional for non-neutral-atom devices.

#### Device-Level Properties

- **`QDMI_DEVICE_PROPERTY_MINATOMDISTANCE`**: Minimum allowed distance between
  atoms (in device length units)

#### Site-Level Properties

- **`QDMI_SITE_PROPERTY_XCOORDINATE`**, **`YCOORDINATE`**, **`ZCOORDINATE`**:
  Spatial coordinates of sites in device coordinate system
- **`QDMI_SITE_PROPERTY_ISZONE`**: Boolean indicating whether a site is a zone
  (flexible atom placement area) or fixed position
- **`QDMI_SITE_PROPERTY_XEXTENT`**, **`YEXTENT`**, **`ZEXTENT`**: Physical
  extent of zone sites (returns `QDMI_ERROR_NOTSUPPORTED` for regular
  fixed-position sites)
- **`QDMI_SITE_PROPERTY_MODULEINDEX`**, **`SUBMODULEINDEX`**: Hierarchical
  module/submodule assignment for modular device architectures

#### Operation-Level Properties

- **`QDMI_OPERATION_PROPERTY_INTERACTIONRADIUS`**: Radius within which an
  operation affects nearby atoms
- **`QDMI_OPERATION_PROPERTY_BLOCKINGRADIUS`**: Radius within which other
  operations are blocked during execution
- **`QDMI_OPERATION_PROPERTY_ISZONED`**: Boolean indicating whether the
  operation is applied to a zone (area) rather than fixed sites
- **`QDMI_OPERATION_PROPERTY_IDLINGFIDELITY`**: Fidelity of idling atoms within
  the operation's interaction area (relevant for zoned operations)
- **`QDMI_OPERATION_PROPERTY_MEANSHUTTLINGSPEED`**: Average speed for atom
  movement operations

These properties enable precise modeling of neutral atom device capabilities.

### Job Property Query and Timeout (Breaking Change)

#### New Job Property Query Functions (Non-Breaking)

Two new functions have been added for querying job properties:

- **`QDMI_job_query_property`**: Client-side function to query job properties
- **`QDMI_device_job_query_property`**: Device-side implementation function

These functions allow clients to retrieve job metadata and previously set
parameter values, enabling better job tracking and debugging.

#### Breaking Change: Timeout Parameter Required

**Breaking Change**: The functions `QDMI_job_wait` and `QDMI_device_job_wait`
now require an additional `timeout` parameter.

**Function Signatures:**

```c
// Before (v1.1.0)
int QDMI_job_wait(QDMI_Job job);
int QDMI_device_job_wait(QDMI_Device_Job job);

// After (v1.2.0)
int QDMI_job_wait(QDMI_Job job, size_t timeout);
int QDMI_device_job_wait(QDMI_Device_Job job, size_t timeout);
```

**Timeout Parameter:**

- Type: `size_t`
- Unit: Seconds
- Value `0`: Wait indefinitely (equivalent to old behavior)
- Non-zero: Maximum wait time in seconds
- New return code: `QDMI_ERROR_TIMEOUT` when timeout expires before job
  completion

**Migration:**

```c
// To maintain v1.1.0 behavior (indefinite wait):
QDMI_job_wait(job, 0);

// Or specify an explicit timeout (e.g., 30 seconds):
int ret = QDMI_job_wait(job, 30);
if (ret == QDMI_ERROR_TIMEOUT) {
    // Handle timeout case
}
```

### Authentication Options (Breaking Change)

#### New Authentication Parameters (Non-Breaking)

Four new authentication options have been added to `QDMI_SESSION_PARAMETER` and
`QDMI_DEVICE_SESSION_PARAMETER` enums to support diverse authentication
mechanisms:

- **`QDMI_SESSION_PARAMETER_AUTHFILE`**: Path to a file containing
  authentication credentials
- **`QDMI_SESSION_PARAMETER_AUTHURL`**: URL endpoint for authentication
- **`QDMI_SESSION_PARAMETER_USERNAME`**: Username for authentication
- **`QDMI_SESSION_PARAMETER_PASSWORD`**: Password for authentication

#### Breaking Change: Enum Value Ordering

**Breaking Change**: The addition of new authentication options has changed the
numeric values of existing enum entries in `QDMI_SESSION_PARAMETER` and
`QDMI_DEVICE_SESSION_PARAMETER`.

**Impact:**

- Code that relies on specific numeric values of enum constants will break
- Code using the enum symbolic names will continue to work correctly

**Migration:**

- **Recommended**: Always use symbolic enum names (e.g.,
  `QDMI_SESSION_PARAMETER_HOST`) rather than numeric values
- If numeric values were stored or transmitted, update
  serialization/deserialization code to use version-aware mapping

**Device Implementation Requirements:**

- Device implementations should document the authentication parameters they
  support
- Unsupported parameters should return `QDMI_ERROR_NOTSUPPORTED`
- New parameters are optional; existing authentication mechanisms remain valid

### Job Status Enum Updates (Breaking Change)

**Breaking Change**: The `QDMI_JOB_STATUS` enum values have been reordered to
better reflect the typical job lifecycle progression.

**Impact:**

- Code relying on numeric values of `QDMI_JOB_STATUS` enum constants will break
- Code using symbolic names will continue to work correctly

**Migration:**

- Use symbolic enum names (e.g., `QDMI_JOB_STATUS_QUEUED`) instead of numeric
  values
- Review any code that performs numeric comparisons or ordering of job status
  values
- Update serialization/deserialization code to be version-aware

### CMake Version Requirement (Breaking Change)

**Breaking Change**: The minimum required CMake version has been raised from
**3.19** to **3.24**.

**Migration:**

- Update your CMake installation to version 3.24 or later
- Update CI/CD pipelines and build documentation to reflect the new requirement
- Most modern Linux distributions and development environments provide CMake
  3.24+

**Rationale:** This change enables better build system features and improved
dependency management.

### Summary of Breaking Changes

For quick reference, here are all breaking changes in v1.2.0:

1. **Duration/length properties**: Changed from `double` to integer types with
   device-specific units
2. **`QDMI_SITE_PROPERTY_ID`**: Renamed to `QDMI_SITE_PROPERTY_INDEX`
3. **Job wait functions**: Now require `timeout` parameter
4. **`QDMI_SESSION_PARAMETER` enums**: Reordered due to new authentication
   options
5. **`QDMI_JOB_STATUS` enum**: Reordered to reflect job lifecycle
6. **CMake**: Minimum version raised to 3.24

<!-- Version links -->

[unreleased]: https://github.com/Munich-Quantum-Software-Stack/QDMI/compare/v1.4.0...HEAD
[1.4.0]: https://github.com/Munich-Quantum-Software-Stack/QDMI/compare/v1.3.3...v1.4.0
[1.3.3]: https://github.com/Munich-Quantum-Software-Stack/QDMI/compare/v1.3.2...v1.3.3
[1.3.2]: https://github.com/Munich-Quantum-Software-Stack/QDMI/compare/v1.3.1...v1.3.2
[1.3.1]: https://github.com/Munich-Quantum-Software-Stack/QDMI/compare/v1.3.0...v1.3.1
[1.3.0]: https://github.com/Munich-Quantum-Software-Stack/QDMI/compare/v1.2.2...v1.3.0
[1.2.2]: https://github.com/Munich-Quantum-Software-Stack/QDMI/compare/v1.2.1...v1.2.2
[1.2.1]: https://github.com/Munich-Quantum-Software-Stack/QDMI/compare/v1.2.0...v1.2.1
[1.2.0]: https://github.com/Munich-Quantum-Software-Stack/QDMI/compare/v1.1.0...v1.2.0

<!-- Other links -->

[CMake presets]: https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html
