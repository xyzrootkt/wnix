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

The command refuses to overwrite an existing destination. Generated projects include their own
SDK and vendored dependencies.

## `wnix update`

Run this from a generated project root to refresh the bundled SDK headers and runtime sources in
`wnix/include/` and `wnix/runtime/` using the assets embedded in the current CLI executable.
Matching files are overwritten; additional project files are left untouched. CMake modules and
vendored dependencies are not changed.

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
