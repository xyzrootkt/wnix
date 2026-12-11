# SDK APIs

Headers are installed under `include/wnix` and copied into each generated project's `wnix/include`
directory. Kernel APIs are freestanding; the SDK does not bundle a C++ runtime or automatically
discover and reserve the kernel's physical memory.

## VGA text output

Include `<wnix/vga_text.hpp>` and create a `VgaTextMode`:

```cpp
#include <wnix/vga_text.hpp>

wnix::VgaTextMode screen;
screen.clear();
screen.write(0, 0, "Hello from wnix");
screen.put(0, 1, '>');
```

The default buffer address is `0xB8000`, with an 80-by-25 character grid. Supply a different
`volatile uint16_t*` to the constructor when appropriate. `put` returns `false` for an out-of-range
coordinate; `write` returns the number of characters written.

VGA text memory is only usable when the machine/boot configuration exposes VGA text mode. A
framebuffer console is generally more suitable for modern boot configurations.

## Framebuffer console

The `standard` template requests a Limine framebuffer and initializes Flanterm with
`wnix::initialize_console`. After initialization:

```cpp
wnix::write("Hello, ");
wnix::writeln("World!");
wnix::writeln();
wnix::write("Value: ");
wnix::write_decimal(42);
wnix::writeln();
wnix::writef("Hex value: %08x\n", 42U);
```

The write functions return `false` if initialization has not succeeded. Additional helpers include
`write_hex` (lowercase hexadecimal, with an optional `0x` prefix), `write_decimal`, and `writef`,
as well as `flush`, `clear`, foreground/background color selection, `reset_text_colors`, and
`dimensions`. `writef` supports `%s`, `%c`, `%d`/`%i`, `%u`, `%o`, `%x`/`%X`, `%p`, and `%%`;
`l`, `ll`, and `z` length modifiers and right-aligned widths up to 64 are supported for values.
Unsupported format specifiers return `false`. Newlines written through `writef` use CRLF.
Colors are selected with `wnix::ConsoleColor`.

Console initialization accepts a Limine framebuffer descriptor and currently requires RGB, 32-bit
pixels. The Flanterm runtime supports one console context.

## Physical page allocator

`<wnix/memory/page_allocator.hpp>` provides `wnix::memory::PageAllocator` for 4 KiB physical
pages. Storage for its bitmap is supplied by the caller:

```cpp
#include <wnix/memory/page_allocator.hpp>

void allocate_page() {
    constexpr uintptr_t region_base = 0x100000;
    constexpr size_t page_count = 256;
    uint8_t bitmap[(page_count + 7) / 8];

    wnix::memory::PageAllocator pages;
    if (!pages.initialize(region_base, page_count, bitmap, sizeof(bitmap)) ||
        !pages.add_region(region_base, page_count * pages.page_size)) {
        return;
    }

    uintptr_t page_address = 0;
    if (!pages.allocate(page_address)) {
        return;
    }
}
```

Initialization marks every page used. `add_region` marks fully contained pages available;
`reserve_region` marks any touched pages used. `allocate` uses a first-fit scan and returns a
physical address. `release` requires an aligned address that currently belongs to an allocated
page.

The allocator is single-threaded and only manages the range provided to `initialize`. Integrate it
with Limine's memory map and reserve the kernel, bootloader data, bitmap, and other occupied memory
before allocating pages.
