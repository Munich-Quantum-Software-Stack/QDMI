# Getting Started

If you want to run your first circuit through QDMI, start with the
[Python example](#getting-started-python). MQT Core already ships everything you
need, including a QDMI driver and the DDSIM simulator.

If you are implementing a driver or a device, the
[C++ example](#getting-started-build) shows how the two interact. It uses QDMI's
example driver and a mock device that returns fixed results.

Both examples run locally. You can try either one without installing the
[QDMI headers](installation.md) separately or setting up a cloud account.

\tableofcontents

## Run a Circuit with MQT Core {#getting-started-python}

Use [uv](https://docs.astral.sh/uv/getting-started/installation/) to create a
project with Python 3.14 and the released MQT Core package. Run these commands
from the directory where you want to keep the project.

```sh
uv init --python 3.14 qdmi-demo
cd qdmi-demo
uv add "mqt-core==4.2.1"
```

uv manages the interpreter and the project's virtual environment. It records the
Python version in `.python-version`, the dependency in `pyproject.toml` and the
resolved versions in `uv.lock`. Keep these files together so you can reproduce
the run on another machine.

Replace the contents of `main.py` with the code below. We first list the devices
in the
[MQT Core catalogue](https://mqt.readthedocs.io/projects/core/stable/qdmi/configuration.html).
We then open DDSIM and run a circuit that measures a single qubit.

```python
from mqt.core.qdmi import ProgramFormat, device_ids, open_device

print(device_ids())
device = open_device("mqt.ddsim.default")
program = """OPENQASM 2.0;
include "qelib1.inc";
qreg q[1];
creg c[1];
measure q[0] -> c[0];
"""
job = device.submit_job(program, ProgramFormat.QASM2, num_shots=8)
job.wait()
print(job.get_counts())
```

Run the program in the project environment.

```sh
uv run --locked main.py
```

The list of devices should include `mqt.ddsim.default`. The circuit measures the
qubit in its initial state, so all eight shots give the same result.

```text
{'0': 8}
```

What happens if you apply an X gate first? Add `x q[0];` just before
`measure q[0] -> c[0];` and run the program again. You should now see
`{'1': 8}`.

If the ID is missing, check which manifest MQT Core selected. If the ID is
listed but opening the device fails, check the library path and symbol prefix in
that manifest. The example driver's `qdmi.conf` below has no effect on MQT Core.

## Build the Local Examples {#getting-started-build}

You need Git, CMake 3.28 or newer, and C11 and C++20 compilers. Configuration
fetches GoogleTest and initially needs network access. From a new checkout:

```sh
git clone --branch v1.4.0 https://github.com/Munich-Quantum-Software-Stack/QDMI.git
cd QDMI

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_QDMI_TESTS=ON -DBUILD_QDMI_DOCS=OFF
cmake --build build --config Release --target qdmi_test
```

This builds the example driver, the mock device and the tests against the
headers in the checkout.

## Verify Discovery, Submission, and Results {#getting-started-checkpoint}

The following tests exercise the same steps as the Python example through the
@ref client_interface.

```sh
ctest --test-dir build -C Release --no-tests=error --output-on-failure \
  -R 'QDMIDriverLoadingTest|ClientVisibleDeviceIdIsStable|QueryDeviceProperties|JobLifecycle|GetHistogram'
```

CTest sets the working directory for each test. The tests write a local
configuration, load the device library, query its properties and submit an
OpenQASM 2 program. Once the job finishes, they read the histogram for program
index zero and check that the counts add up to the requested number of shots.

The driver tests also cover missing libraries, duplicate device IDs and recovery
after a failed allocation. Read-only sessions skip the tests that submit jobs or
retrieve results. The corresponding read/write tests should pass.

To run the full suite, use the following command.

```sh
ctest --test-dir build -C Release --output-on-failure
```

The assertions and API calls are in
[`test/test_qdmi.cpp`](https://github.com/Munich-Quantum-Software-Stack/QDMI/blob/v1.4.0/test/test_qdmi.cpp),
with session and configuration setup in
[`test/utils/test_impl.cpp`](https://github.com/Munich-Quantum-Software-Stack/QDMI/blob/v1.4.0/test/utils/test_impl.cpp).
These tests also run in QDMI's CI.

## Follow the Application Workflow {#getting-started-workflow}

An application talks to the driver through the @ref client_interface.

1. Allocate a @ref QDMI_Session with @ref QDMI_session_alloc, set the driver's
   supported session parameters, and call @ref QDMI_session_init.
2. Query @ref QDMI_SESSION_PROPERTY_DEVICES, then inspect each device's @ref
   QDMI_DEVICE_PROPERTY_ID, capabilities, sites, and operations. The returned
   handles belong to this session.
3. Prepare a program in a supported format. Create a @ref QDMI_Job with @ref
   QDMI_device_create_job, set parameters such as @ref
   QDMI_JOB_PARAMETER_SHOTSNUM, and call @ref QDMI_job_set_programs. Even a
   single program is a list of length one. Text payload sizes include exactly
   one trailing null byte; binary payloads retain their bytes.
4. Submit with @ref QDMI_job_submit, then use @ref QDMI_job_check or @ref
   QDMI_job_wait to follow execution. Check the terminal status before
   interpreting the available results. Read them with @ref QDMI_job_get_results
   using the input program's index. Variable-size queries first request the
   required byte size, then fill an appropriately sized buffer.
5. Free the job with @ref QDMI_job_free, then release the session with @ref
   QDMI_session_free after its handles are no longer needed. Keep the driver
   library loaded throughout those lifetimes.

Check every return code. Supported formats, program counts, optional results,
and authentication methods depend on the selected implementation. The example
driver grants read/write access for any nonempty token. You do not need real
credentials to run these tests.

## Diagnose Configuration and Loading Failures {#getting-started-diagnostics}

The example driver reads `QDMI_CONF`, or `qdmi.conf` in the current working
directory when the variable is unset. Each device line contains:

```text
/path/to/libdevice.so PREFIX deployment.device-id
```

Use the platform's library suffix (`.so`, `.dylib`, or `.dll`), the
implementation's exact symbol prefix, and a unique, nonempty ID. Relative
library paths are resolved from the process's working directory. The example
allows configuration files under the current working directory or the user's
home directory after resolving symlinks. This format and path policy belong to
the example driver; other drivers can choose different configuration.

| Symptom                                                  | Check                                                                                                                      |
| -------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------- |
| Configuration cannot be opened or its path is rejected   | Check `QDMI_CONF`, the working directory, file permissions, and the example's allowed configuration directories.           |
| Device library cannot be loaded                          | Check its path, platform/architecture, and required shared-library dependencies.                                           |
| Required symbol cannot be resolved                       | Check the symbol prefix and that the library implements the selected QDMI version.                                         |
| Configuration is rejected                                | Supply exactly three fields per device line and unique IDs.                                                                |
| Session or job access is denied                          | Check the selected implementation's authentication and access policy. The mock requires a nonempty token for job creation. |
| A format, program count, query, or result is unsupported | Check capabilities and return codes; select a supported operation rather than assuming every optional feature is present.  |

Use trusted configuration files and libraries: loading a device library runs
native code in the application process. For the ABI check and handle ownership,
see the [architecture](rationale.md).

## Move to a Simulator or External Device {#getting-started-runtime}

[MQT Core's QDMI guides](https://mqt.readthedocs.io/projects/core/stable/qdmi/index.html)
cover its runtime installation, local DDSIM execution, C++ and Python APIs, and
SDK adapters. The
[QDMI execution tutorial](https://mqt.readthedocs.io/projects/core/stable/tutorials/qdmi_execution.html)
walks through device discovery, compilation, submission, and result checks using
the bundled DDSIM simulator. Its builtin driver supplies configured devices such
as `mqt.ddsim.default`; manifest discovery and `builtin_driver` helpers are MQT
Core conveniences. Follow its
[configuration guide](https://mqt.readthedocs.io/projects/core/stable/qdmi/configuration.html)
for library registration and its
[Slurm guide](https://mqt.readthedocs.io/projects/core/stable/qdmi/slurm.html)
for scheduler integration.

### Configure an External Device {#getting-started-external}

Before switching devices, check which programs the target accepts. For example,
the
[Pasqal QDMI device](https://github.com/munich-quantum-software/pasqal-qdmi-device)
accepts a Pulser sequence with a measurement. You cannot reuse the OpenQASM 2
program above by simply changing the device ID.

Follow the provider's instructions to install the device library, register it
with your driver and configure access. Remote jobs may incur charges.

| Device                                                                                | Installation and configuration                                                                                                                                                            |
| ------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [Amazon Braket](https://github.com/munich-quantum-software/amazon-braket-qdmi-device) | [Installation](https://amazon-braket-qdmi-device.readthedocs.io/stable/installation.html) and [configuration](https://amazon-braket-qdmi-device.readthedocs.io/stable/configuration.html) |
| [IBM](https://github.com/munich-quantum-software/ibm-qdmi-device)                     | [Installation](https://ibm-qdmi-device.readthedocs.io/stable/installation.html) and [session settings](https://ibm-qdmi-device.readthedocs.io/stable/api.html)                            |
| [IQM](https://github.com/iqm-finland/QDMI-on-IQM)                                     | [Device and authentication guide](https://iqm-finland.github.io/QDMI-on-IQM/)                                                                                                             |
| [Pasqal](https://github.com/munich-quantum-software/pasqal-qdmi-device)               | [Installation](https://pasqal-qdmi-device.readthedocs.io/stable/installation.html) and [authentication](https://pasqal-qdmi-device.readthedocs.io/stable/authentication.html)             |
