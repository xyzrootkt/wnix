# SDK development

## Build and test

The root `Makefile` wraps the CMake build:

```sh
make
make test
make examples
make format
```

- `make all` configures and builds the SDK, CLI, and test target.
- `make test` builds and runs CTest.
- `make examples` configures and builds projects under `examples/`.
- `make format` formats C/C++ files under the source, template, and example trees; it skips build
  and vendored directories. `make format-check` checks without modifying files.
- `make install` installs the CLI and SDK.

Set `BUILD_DIR=path` to use another root build directory. `make format` requires `clang-format`.

Equivalent direct CMake commands:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build
```

The default installation prefix is `~/.local/share/wnix`. Override it at configure time with
`-DCMAKE_INSTALL_PREFIX=/path`.

## Project layout

- `tools/wnix/` implements the C++ CLI and embeds assets from templates, CMake modules, headers,
  runtime sources, and vendored dependencies.
- `kernel/include/wnix/` contains public SDK headers.
- `kernel/runtime/` contains freestanding startup code, including C++ constructor initialization
  and x86_64 interrupt stubs.
- `cmake/` contains kernel and dependency helpers.
- `templates/` contains projects embedded by the CLI.
- `tests/` contains host-side API tests.

When adding a runtime or header used by generated projects, keep the asset embedding and install
paths in sync. Generated projects should build without access to the wnix checkout.
