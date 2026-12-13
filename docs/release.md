# Preparing WireFlow 0.1.1

Build from the repository root with CMake 3.16 or newer, a C++17 toolchain, and
a Python environment for the release tools. The shipped Python package supports
Python 3.7 or newer. Keep `project(WireFlow VERSION ...)` in `CMakeLists.txt`,
`version` in `python/pyproject.toml`, `PROJECT_NUMBER` in `docs/Doxyfile`, and
the changelog entry in sync.

## Build the C++ package

The archive contains the public headers, the relocatable CMake package, the
C++ guide, and the CMake helper reference. Build it from a fresh staging
directory.

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_LIBDIR=lib -DBUILD_TESTING=OFF
cmake --build build-release --config Release
cmake --install build-release --config Release --prefix build-release/package/WireFlow-0.1.1
cmake -E copy docs/cpp.md docs/cmake-api.md CHANGELOG.md build-release/package/WireFlow-0.1.1/
cmake -E make_directory dist/0.1.1
cmake -E chdir build-release/package cmake -E tar cf ../../dist/0.1.1/WireFlow-0.1.1-cpp.zip --format=zip WireFlow-0.1.1
```

Extract the archive and point a separate consumer project at the extracted
`WireFlow-0.1.1` directory with `CMAKE_PREFIX_PATH`. Configure it with
`find_package(WireFlow 0.1.1 EXACT CONFIG REQUIRED)` and link
`WireFlow::WireFlow` to verify the installed package. The
[C++ guide](cpp.md) shows how to configure a Protobuf consumer.

## Build the Python distributions

```sh
python -m pip install build twine
python -m build --outdir dist/0.1.1 python
python -m twine check --strict dist/0.1.1/wireflow_protobuf-0.1.1-py3-none-any.whl dist/0.1.1/wireflow_protobuf-0.1.1.tar.gz
```

Install the wheel in a clean Python environment and run the base tests.

```sh
python -m pip install --no-index dist/0.1.1/wireflow_protobuf-0.1.1-py3-none-any.whl
python -m unittest discover -s python/tests -v
```

## Verify and share the release

- Run the C++ tests with Protobuf examples enabled and run the Python example tests against the generated schemas. The [C++ guide](cpp.md) and [Python guide](python.md) list the commands.
- Generate and check both API references using the [API documentation guide](api.md).
- Verify the installed wheel on Python 3.7 and a current Python. Check both the wheel and source distribution with Twine. Record SHA-256 checksums for the three distribution files.
- Confirm the project license and the distribution channel for the release. The Python distribution name is `wireflow-protobuf`, with the import `wireflow`. PyPI's existing `wireflow` distribution belongs to a separate project. [PyPI listing](https://pypi.org/project/wireflow/)
- Use the `0.1.1` changelog entry as the release notes and attach the checked artifacts to the release for `v0.1.1`.
