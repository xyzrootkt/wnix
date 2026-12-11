# Project templates

Use `wnix templates` to list the templates available in the CLI. Template names are matched
case-insensitively.

## `Minimal`

A Limine-ready kernel entry point with a halt loop. Use it as a small starting point when you want
to add kernel facilities yourself. The startup runtime initializes global C++ constructors and
then calls `kmain`.

## `VGA`

A minimal kernel using the SDK's `wnix::VgaTextMode` helper for VGA text-buffer output. The startup
runtime initializes global C++ constructors and then calls `kmain`.

## `standard`

A higher-half x86_64 kernel with a Limine framebuffer request, a Flanterm framebuffer console, and
the `wnix::write`, `wnix::writeln`, `wnix::write_hex`, `wnix::write_decimal`, and `wnix::writef`
helpers. It registers a fatal handler for CPU exceptions and initializes COM1 before framebuffer
setup. Exceptions, including page-fault addresses, are reported to serial and the framebuffer;
panic messages use both outputs. After interrupt initialization, the template enables line-based
`wnix::scanf` input from both the PS/2 keyboard (`wnix::stdin`) and COM1 (`wnix::serin`). Run QEMU
with `-serial stdio` to see serial output. The startup runtime initializes global C++ constructors
before calling `kmain`. Its CMake project exports `build/compile_commands.json` for clangd.

Each generated project contains a copy of the SDK headers, CMake modules, runtime sources, and
vendored dependencies it needs. CMake configuration files are part of the generated project, so
you can change the kernel target and source list without editing the installed SDK.

## Generating a project

```sh
wnix new my-kernel --template VGA
```

By default, the CLI creates `my-kernel/` in the current directory and runs `git init` there. Use
`--output DIR` to select the parent directory and `--no-git` to skip repository initialization.
