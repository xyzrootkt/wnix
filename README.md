# wnix

> [!WARNING]
> wnix is experimental and is not suitable for production kernels or operating systems.

wnix is a small, freestanding C++ OS development kit. The initial SDK includes x86 VGA text output and a bitmap-backed physical page allocator.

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

The C++ CLI embeds template, CMake, and SDK header contents into its executable at build time. Generated projects contain a copy of the SDK headers and CMake modules, so they can be built independently of the wnix checkout. Projects are initialized as Git repositories by default; pass `--no-git` to skip this. `Minimal` starts with a Limine-ready halt loop; `VGA` adds VGA text output.

`wnix elf` builds the project and reports its ELF path. `wnix iso` builds a hybrid BIOS/UEFI Limine ISO named after the project under `build/` and requires Limine v11.x-binary plus `xorriso`. If the project has no `limine.conf`, wnix generates a default boot entry in the ISO staging directory. The Nix dev shell provides the required tools; outside Nix, set `WNIX_LIMINE_DIR` to the directory containing the Limine boot files and ensure `limine` and `xorriso` are on `PATH`.

## SDK headers

Include `wnix/vga_text.hpp` for writing characters to the VGA text buffer at `0xB8000`. `wnix/memory/page_allocator.hpp` provides a `PageAllocator` for managing 4 KiB physical pages. The allocator uses caller-provided bitmap storage; initialize it, add usable memory regions, and reserve memory occupied by the kernel, firmware data, or other boot-time structures before allocating.

`PageAllocator` is a single-threaded boot-time primitive. Synchronization and integration with a bootloader's memory map are the kernel's responsibility.

## Development

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build
```

The default install prefix is `~/.local/share/wnix`. This installs the CLI to `bin/wnix`, SDK headers to `include/wnix`, and CMake modules and templates under `share/wnix`. Override the location with `-DCMAKE_INSTALL_PREFIX=/path` when configuring or `cmake --install build --prefix /path`.
