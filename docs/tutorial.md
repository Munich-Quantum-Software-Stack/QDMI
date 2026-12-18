# Implement a QDMI device

What does it take to make a device available through QDMI? In this tutorial, we
implement a one-qubit device in C++ and test it as we go. Our device accepts one
OpenQASM 2 program and always returns the same probabilities, 0.5 for each
outcome. This lets us focus on the Device Interface without having to implement
a simulator.

In [Getting Started](getting_started.md), an application calls the @ref
client_interface of a driver. The driver, in turn, loads a device library and
calls its @ref device_interface. Here we implement the functions that the driver
calls. The tests call them directly, so we can check each step without setting
up a driver.

## Checkpoints

1. @ref tutorial-global "Initialize and finalize the library"
2. @ref tutorial-session "Open a device session"
3. @ref tutorial-query "Report device properties"
4. @ref tutorial-jobs "Submit a program and read its result"

## Generate the project {#tutorial-create}

Use Git, CMake 3.28 or newer, a C11 compiler and a C++20 compiler. The first
configure downloads GoogleTest. These commands use a POSIX shell and the
development version of the [device template](templates.md). The numbered
checkpoints are new in 1.4.1. Use the same QDMI checkout for generation and
compilation.

```sh
git clone --branch develop https://github.com/Munich-Quantum-Software-Stack/QDMI.git
cd QDMI
cmake -S . -B build/tutorial -DQDMI_GENERATE_TEMPLATE=ON \
  -DTEMPLATE_PREFIX=MY -DTEMPLATE_TEST_SUITE=ON \
  -DTEMPLATE_PATH="$PWD/build/tutorial/device" \
  -DBUILD_QDMI_TESTS=OFF -DBUILD_QDMI_EXAMPLES=OFF
cmake --build build/tutorial --target qdmi-template
cmake -S build/tutorial/device -B build/tutorial/work \
  -DCMAKE_BUILD_TYPE=Release -DFETCHCONTENT_SOURCE_DIR_QDMI="$PWD"
```

Run the remaining commands from the QDMI root directory. You will edit
`build/tutorial/device/src/my_device.cpp`. The corresponding tests are in
`build/tutorial/device/test/checkpoints.cpp`.

**Generate the project only once.** Running the generator again overwrites your
edits. Use the following commands to build the tests and list the four
checkpoints.

```sh
cmake --build build/tutorial/work --config Release --target my-qdmi-device-test
ctest --test-dir build/tutorial/work -C Release -N
```

You should see `checkpoint-1` through `checkpoint-4`. Try running the first test
before making any changes.

```sh
ctest --test-dir build/tutorial/work -C Release --no-tests=error --output-on-failure -R '^checkpoint-1$'
```

The test fails because the generated initialization function still returns
`QDMI_ERROR_NOTIMPLEMENTED`. Let's fix that first.

## 1. Initialize and finalize the library {#tutorial-global}

The driver initializes the library before it opens the first session and
finalizes it after it closes the last one. Our device has no global resources to
manage, so both functions can simply return `QDMI_SUCCESS`.

Add the headers below and replace the two functions in `my_device.cpp`. Leave
the remaining functions in place for now.

\snippet tutorial_device.cpp lifecycle

After each edit, rebuild before running the corresponding test.
`--no-tests=error` catches a misspelled test name or a missing test suite.

```sh
cmake --build build/tutorial/work --config Release --target my-qdmi-device-test
ctest --test-dir build/tutorial/work -C Release --no-tests=error --output-on-failure -R '^checkpoint-1$'
```

## 2. Open a device session {#tutorial-session}

Replace the empty session structure and the allocation, parameter,
initialization and free functions. A device session owns the state for one
connection. Callers only see an opaque handle.

This mock accepts any nonempty, null-terminated token. It remembers whether one
was provided. A null value probes support without setting a token.
Initialization fails without a token and can succeed only once. The test also
checks that callers cannot change the token after initialization. Real devices
define their own authentication policy.

\snippet tutorial_device.cpp session

```sh
cmake --build build/tutorial/work --config Release --target my-qdmi-device-test
ctest --test-dir build/tutorial/work -C Release --no-tests=error --output-on-failure -R '^checkpoint-2$'
```

## 3. Report device properties {#tutorial-query}

How much space does the caller need for a device name? A caller can pass a null
output pointer to learn the byte count, then allocate a buffer and repeat the
query. The count includes the terminating null byte.

Add the helper below and replace the device property query. A `std::span` keeps
the data and its extent together. Its `size_bytes()` works for both a name and a
numeric property such as the qubit count. `std::to_array` keeps the terminator
of each string literal. The stable ID comes from the template.

\snippet tutorial_device.cpp properties

An uninitialized session gives @ref QDMI_ERROR_BADSTATE. An undersized buffer or
invalid enum value gives @ref QDMI_ERROR_INVALIDARGUMENT. A valid property that
the device does not offer gives @ref QDMI_ERROR_NOTSUPPORTED.

```sh
cmake --build build/tutorial/work --config Release --target my-qdmi-device-test
ctest --test-dir build/tutorial/work -C Release --no-tests=error --output-on-failure -R '^checkpoint-3$'
```

## 4. Submit a program and read its result {#tutorial-jobs}

The caller can reuse its program buffer as soon as the setter returns. How do we
make sure the job still has the right program when we submit it?

Replace the job structure and the functions below. Store a copy of the program
in the job, including the terminating null byte. The test overwrites the
original buffer and reads the copy back with @ref QDMI_device_job_get_program.

Our device accepts exactly one program. A null program list lets the caller
check whether the device supports the requested format and count without setting
a program.

\snippet tutorial_device.cpp program

This mock completes synchronously. Submitting twice or requesting results before
completion is a state error. Only input index zero is valid. The dense
probabilities for outcomes zero and one are both 0.5. The test checks the actual
values as well as the buffer size.

\snippet tutorial_device.cpp result

```sh
cmake --build build/tutorial/work --config Release --target my-qdmi-device-test
ctest --test-dir build/tutorial/work -C Release --no-tests=error --output-on-failure -R '^checkpoint-4$'
```

## Check the whole device {#tutorial-next-steps}

Run all four checkpoints together. Each creates and releases its own resources.

```sh
ctest --test-dir build/tutorial/work -C Release --no-tests=error --output-on-failure
```

Compare your changes with `examples/tutorial/tutorial_device.cpp` in the QDMI
checkout. The documentation extracts its examples from this file. The
checkpoints cover the functions above. A production library also needs the
remaining entry points, complete metadata, and the behavior specified by the
@ref device_interface. See the [C++ example](examples.md) for a larger
implementation.

When extending the device, switch to the [conformance tests](testing.md). Remove
`test/checkpoints.cpp` from the generated project and configure it again to use
`test/test_my_device.cpp`. Expect failures until the remaining device functions
and the device-specific test fixture are complete.
