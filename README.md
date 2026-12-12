# wnix

> [!WARNING]
> wnix is experimental and is not suitable for production kernels or operating systems.

wnix is a small, freestanding C++ OS development kit. The SDK includes x86 VGA text output, a bitmap-backed physical page allocator, x86_64 port I/O, and exception/interrupt handling with a remapped legacy PIC.

See the [documentation index](docs/index.md) for setup instructions, CLI usage, templates, and SDK APIs.

## Create a kernel project

With Nix:

```sh
nix develop
wnix templates
wnix new my-kernel --template VGA
cd my-kernel
wnix elf
wnix iso
```

Without Nix, build the CLI with `cmake -S . -B build && cmake --build build --target wnix`, then run `build/tools/wnix/wnix templates` or `build/tools/wnix/wnix new my-kernel --template VGA`. The CLI can also be built on its own with `cd tools/wnix && cmake -S . -B build`.

The C++ CLI embeds templates and uses the installed SDK CMake modules, headers, runtime sources, and Flanterm dependencies for builds. Generated projects contain no copied `wnix/` directory. Projects are initialized as Git repositories by default; pass `--no-git` to skip this. `Minimal` starts with a Limine-ready halt loop; `VGA` adds VGA text output; `standard` initializes a Flanterm framebuffer console with `wnix::write`, `wnix::writeln`, `wnix::write_hex`, `wnix::write_decimal`, `wnix::writef`, formatted keyboard/serial input, ACPI, VFS, PCI/AHCI, memory, and timer APIs.

`wnix elf` builds the project and reports its ELF path. `wnix iso` builds a hybrid BIOS/UEFI Limine ISO named after the project under `build/` and requires Limine v11.x-binary plus `xorriso`. `wnix run` builds and launches that ISO in QEMU. If the project has no `limine.conf`, wnix generates a default boot entry in the ISO staging directory. The Nix dev shell provides the required tools; outside Nix, set `WNIX_LIMINE_DIR` to the directory containing the Limine boot files and ensure `limine` and `xorriso` are on `PATH`.

Run `wnix update` from a generated project root to verify and print the SDK paths currently used
by the CLI.

## SDK headers

Include `wnix/vga_text.hpp` for writing characters to the VGA text buffer at `0xB8000`. `wnix/memory/page_allocator.hpp` provides a `PageAllocator` for managing 4 KiB physical pages. The allocator uses caller-provided bitmap storage; initialize it, add usable memory regions, and reserve memory occupied by the kernel, firmware data, or other boot-time structures before allocating.

`PageAllocator` is a single-threaded boot-time primitive. Synchronization and integration with a bootloader's memory map are the kernel's responsibility.

For x86_64 kernels, include `<wnix/arch/x86_64/interrupts.hpp>` and call
`wnix::arch::x86_64::initialize_interrupts()` before enabling IRQs. It installs exception and PIC
vectors, initializes floating-point/SSE state, and leaves PIC IRQ lines masked. Register a handler
with `set_interrupt_handler(vector, handler)`, unmask a legacy IRQ with `enable_irq(irq)`, then
call `enable_interrupts()`. PIC end-of-interrupt signaling is handled by the dispatcher. Port
helpers in `<wnix/arch/x86_64/port_io.hpp>` provide 8-, 16-, and 32-bit input/output operations.

The initial interrupt controller support targets one CPU and the legacy 8259 PIC; APIC routing,
per-CPU IDTs, AVX state preservation, and user-mode transitions are not implemented. Unhandled CPU
exceptions halt the kernel.

## Development

```sh
make
make test
make examples
make format
```

`make format` requires `clang-format`. Use `make format-check` to check formatting without changing files. Override `BUILD_DIR` to use a different root build directory.

The equivalent CMake commands are:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build
```

The default install prefix is `~/.local/share/wnix`. This installs the CLI to `bin/wnix`, SDK headers to `include/wnix`, and CMake modules and templates under `share/wnix`. Override the location with `-DCMAKE_INSTALL_PREFIX=/path` when configuring or `cmake --install build --prefix /path`.
