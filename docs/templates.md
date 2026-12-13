# Template

<!-- IMPORTANT: Keep the line above as the first line. -->

<!-- This file is a static page and included in the ./CMakeLists.txt file. -->

Generate a standalone C++20 project to implement the Device Interface. It
includes a shared library, conformance tests and a Python package. To build a
small mock one step at a time, follow the [device tutorial](tutorial.md).

\tableofcontents

## Generate a project {#template-create}

Choose a short symbol prefix for your library. The commands below use `MY`. Run
them from the root of the QDMI checkout. CMake downloads the build dependencies
during the first configuration.

```sh
cmake -S . -B build/template -DQDMI_GENERATE_TEMPLATE=ON -DTEMPLATE_PREFIX=MY
cmake --build build/template --target qdmi-template
cd ../my-qdmi-device
```

The prefix determines the exported function names, generated headers and Python
package name. CMake creates the project next to the QDMI checkout. Set
`-DTEMPLATE_PATH="$PWD/your-directory"` at configuration time to choose a
different location. Regenerating the template overwrites the generated files.
Save your edits first.

## Configure the device {#template-configure}

A project generated from a Git checkout pins `QDMI_REV` to the generating
commit. A release archive uses the corresponding version tag. To select a
different QDMI revision, set `QDMI_REV` and its compatible `QDMI_VERSION` in
`cmake/ExternalDependencies.cmake`. Native tests require a revision that
provides the [device conformance checks](testing.md).

The generated project assigns the default stable ID `my.default` to its device
implementation. Set the project-specific `MY_QDMI_DEVICE_ID` CMake cache
variable to change it. The device reports that default through
`QDMI_DEVICE_PROPERTY_ID`. A driver can override it for each configured device.

The device target calls `configure_qdmi_device_target` to export its default
stable ID and symbol prefix as `QDMI_DEVICE_ID` and `QDMI_DEVICE_PREFIX`.
Consumers use this metadata to discover the device without loading its library
or linking the device to the consuming library.

The device target also calls `configure_qdmi_exports` to restrict shared-library
exports to the prefixed device interface on ELF and Apple systems. See @ref
installation-exports "export control" for additional public symbols and platform
behavior.

## Implement the device {#template-working}

Start in `src/my_device.cpp`. Replace each `QDMI_ERROR_NOTIMPLEMENTED` stub with
the behavior specified by the @ref device_interface. For optional features that
the device does not offer, return @ref QDMI_ERROR_NOTSUPPORTED where the
interface allows it. Add new source files to the device target in
`src/CMakeLists.txt`.

QDMI entry points have C linkage, so exceptions must not escape them. Catch
exceptions directly at entry points that call throwing C++ code, map
`std::bad_alloc` to \ref QDMI_ERROR_OUTOFMEM, and map unexpected exceptions to
\ref QDMI_ERROR_FATAL. Catch provider-specific exceptions first when a more
precise QDMI status applies. A function-try-block keeps this boundary local and
does not require wrapping non-throwing entry points.

## Build and test the library {#template-building}

Run these commands from the generated project. Keep the native build in
`build/native` so that packaging can use its own build directory.

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release -DBUILD_MY_QDMI_TESTS=ON
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --no-tests=error --output-on-failure
```

The conformance checks call your library through the Device Interface. Expect
failures while stubs remain. Adapt the fixture in `test/test_my_device.cpp` to
your implementation as described in [Device Testing](testing.md).

## Package the library for Python {#template-python}

The generated project already contains `pyproject.toml` and `uv.lock`. Use
[uv](https://docs.astral.sh/uv/getting-started/installation/) to select Python
3.14, build the package and run the Python tests.

```sh
uv python pin 3.14
uv run --locked --group test pytest test/python
uv run --locked my-qdmi --lib_path
uv build
```

The command-line tool prints the path to the shared library in the project
environment. The tests check that the package can locate the library, headers
and CMake files. They complement the native tests above.

`uv build` writes a source distribution and a wheel to `dist/`. To check the
wheel in a fresh environment, run the following command with a single wheel in
that directory.

```sh
uv run --isolated --no-project --python 3.14 --with dist/*.whl my-qdmi --lib_path
```

The printed path should now point inside the temporary environment.
