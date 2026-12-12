# CLI reference

Run `wnix --help` for the command summary.

## `wnix templates`

Print the template names embedded in the CLI executable.

## `wnix new`

```text
wnix new NAME --template TEMPLATE [--output DIRECTORY] [--no-git]
```

- `NAME` is the project directory name and the name substituted into the generated CMake project.
  It may contain letters, numbers, `_`, and `-`.
- `--template` or `-t` selects a template. Names are matched case-insensitively.
- `--output` or `-o` chooses the parent directory. The default is the current directory.
- Git is initialized by default. `--no-git` skips initialization.

The command refuses to overwrite an existing destination. Generated projects use the installed
SDK CMake modules, headers, runtime sources, and vendored dependencies; they do not copy a `wnix/`
directory.

## `wnix update`

Run this from a generated project root to verify and report the installed SDK paths. Updates are
provided by reinstalling or upgrading wnix; project files are not modified.

## `wnix elf`

Run CMake configuration and build in the current kernel project, then report its ELF path. The
command expects a `CMakeLists.txt` in the current directory and exactly one `.elf` file under
`build/`.

## `wnix iso`

Build the kernel and create a hybrid BIOS/UEFI Limine ISO under `build/`. A project-specific
`limine.conf` is used when present; otherwise wnix generates a default boot entry for the built
kernel.

wnix searches for the required Limine boot files in `$WNIX_LIMINE_DIR` and then
`~/.local/share/wnix/limine`. It also invokes `limine` and `xorriso`, which must be available on
`PATH`. The Nix development shell supplies these tools.

## `wnix run`

Build the kernel, create its ISO, and launch `qemu-system-x86_64` with a 256 MiB RAM limit,
COM1 attached to the terminal, and the generated ISO as the boot CD.

## `wnix docs`

Generate searchable Doxygen HTML in `build/docs/html/index.html`. Doxygen must be installed on
`PATH`; the Nix development shell provides it.
