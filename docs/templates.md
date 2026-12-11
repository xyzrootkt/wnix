# Project templates

Use `wnix templates` to list the templates available in the CLI. Template names are matched
case-insensitively.

## `Minimal`

A Limine-ready kernel entry point with a halt loop. Use it as a small starting point when you want
to add kernel facilities yourself.

## `VGA`

A minimal kernel using the SDK's `wnix::VgaTextMode` helper for VGA text-buffer output.

## `standard`

A higher-half x86_64 kernel with a Limine framebuffer request, a Flanterm framebuffer console, and
the `wnix::write`/`wnix::writeln` helpers. It registers a fatal handler for CPU exceptions and
enables IRQ1 for a basic PS/2 keyboard example that reports scancodes through the framebuffer
console. The handler retains only one pending scancode, so rapid input may be coalesced.

Each generated project contains a copy of the SDK headers, CMake modules, runtime sources, and
vendored dependencies it needs. CMake configuration files are part of the generated project, so
you can change the kernel target and source list without editing the installed SDK.

## Generating a project

```sh
wnix new my-kernel --template VGA
```

By default, the CLI creates `my-kernel/` in the current directory and runs `git init` there. Use
`--output DIR` to select the parent directory and `--no-git` to skip repository initialization.
