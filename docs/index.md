# wnix documentation

wnix is an experimental, freestanding C++ SDK for building small x86 operating-system kernels. It
provides a project generator, Limine-based ELF/ISO tooling, basic kernel helpers, and self-contained
starter templates.

> [!WARNING]
> wnix is experimental and is not suitable for production kernels.

## Guides

- [Getting started](getting-started.md): install prerequisites, generate a project, build an ELF and
  boot an ISO.
- [CLI reference](cli.md): commands, options, output paths, and Limine requirements.
- [Templates](templates.md): choose and customize `Minimal`, `VGA`, or `standard`.
- [SDK APIs](sdk.md): framebuffer console, VGA text output, physical page allocation, and panic handling.
- [x86_64 interrupts and ports](x86_64.md): exceptions, legacy PIC IRQs, port I/O, and serial diagnostics.
- [Development](development.md): build, test, format, and install the SDK.

## API reference

Run `make docs` or `cmake --build build --target wnix_docs` to generate searchable, dynamic Doxygen
HTML from the SDK headers. The output is written to `build/docs/html/index.html`.

## Scope

Generated kernels currently target x86_64 and use higher-half ELF load segments with Limine. The
interrupt runtime handles CPU vectors 0–31 and remaps the legacy 8259 PIC IRQs to vectors 32–47.
APIC routing, SMP, user-mode transitions, and AVX state preservation are not implemented.
