# Getting started

## Prerequisites

The recommended environment is Nix:

```sh
nix develop
```

The development shell provides the build tools, Limine v11.x-binary, `xorriso`, and QEMU. Without
Nix, install CMake, a C/C++ compiler, an assembler, Git, Limine v11.x-binary, `xorriso`, and
`qemu-system-x86_64`. For ISO creation, make sure `limine` and `xorriso` are on `PATH` and set
`WNIX_LIMINE_DIR` to the directory containing `limine-bios.sys`, `limine-bios-cd.bin`, and
`limine-uefi-cd.bin`.

## Generate a kernel

List available templates, then create a project:

```sh
wnix templates
wnix new my-kernel --template standard
cd my-kernel
```

`wnix new` creates the project in the current directory by default and initializes a Git
repository. Use `--output DIRECTORY` to choose another parent directory or `--no-git` to skip Git
initialization. Project names may contain letters, numbers, underscores, and hyphens.

Generated projects include their own SDK headers, CMake modules, runtime sources, and bundled
Flanterm files; they do not depend on the wnix checkout after generation.

## Build and boot

Build the kernel ELF and create a bootable ISO:

```sh
wnix elf
wnix iso
qemu-system-x86_64 -cdrom build/my-kernel.iso
```

The default ISO uses a framebuffer display. `-serial stdio` only shows output written to a serial
port; the `standard` template's Flanterm console is framebuffer-based.

`wnix elf` writes build products under `build/`. `wnix iso` uses the project's `limine.conf` if
present; otherwise it creates a default Limine entry in the ISO staging directory. The resulting
ISO is named after the project.

## Build without the Nix CLI

The SDK repository can build the generator with CMake:

```sh
cmake -S . -B build
cmake --build build --target wnix
build/tools/wnix/wnix templates
build/tools/wnix/wnix new my-kernel --template standard
```

For the remaining CLI commands, run the generated `wnix` executable from the kernel project
directory. ISO creation still requires the Limine files and `xorriso`.
