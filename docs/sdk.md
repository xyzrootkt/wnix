# SDK APIs

Headers are installed under `include/wnix` and copied into each generated project's `wnix/include`
directory. The startup runtime runs global C++ constructors before calling `kmain`, but the SDK does
not bundle a full C++ standard library or automatically discover and reserve the kernel's physical
memory.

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
`l`, `ll`, and `z` length modifiers and right-aligned widths up to 64 are supported. Pass arguments
matching their format specifiers. Unsupported format specifiers return `false`. Newlines written
through `writef` use CRLF.
Colors are selected with `wnix::ConsoleColor`.

Console initialization accepts a Limine framebuffer descriptor and currently requires RGB, 32-bit
pixels. The Flanterm runtime supports one console context.

## Formatted input

After `wnix::arch::x86_64::initialize_interrupts()`, call `wnix::initialize_input()` before
enabling interrupts. This installs the keyboard IRQ handler and initializes COM1 input. The
one-argument `wnix::scanf(format, ...)` reads from `wnix::stdin` (the PS/2 keyboard); pass
`wnix::serin` to read from COM1:

```cpp
int number = 0;
wnix::scanf(wnix::stdin, "%d", &number);

char name[32];
wnix::scanf(wnix::serin, "%31s", name);
```

Input is read one line per call, echoed to the framebuffer when available, and supports backspace
editing. The scanner returns the number of assigned fields, or `-1` if input is uninitialized or
the source is invalid. Supported conversions are `%d`, `%i`, `%u`, `%o`, `%x`/`%X`, `%p`, `%c`,
`%s`, and `%%`, with `hh`, `h`, `l`, `ll`, and `z` integer length modifiers. `%s` requires an
explicit field width to bound writes; for example, use `%31s` for a 32-byte buffer. The line
buffer holds up to 255 characters. Floating-point conversions and scansets are not supported.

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

## Serial diagnostics and panic handling

`<wnix/arch/x86_64/serial.hpp>` provides `SerialPort`, a polling 16550 UART writer that defaults to
COM1 (`0x3f8`) and configures 38400 baud, 8N1. Initialize it before use; each transmit wait is
bounded, so an unavailable UART does not block the kernel indefinitely:

```cpp
#include <wnix/arch/x86_64/serial.hpp>

wnix::arch::x86_64::SerialPort serial;
serial.initialize();
serial.writeln("Kernel booting");
serial.write_hex(0xB8000);
serial.writeln();
```

`<wnix/debug/panic.hpp>` provides `wnix::debug::panic(serial, message)`, which reports the panic
to serial and to the framebuffer console if it has been initialized, disables interrupts, and
halts the CPU. `wnix::debug::halt()` is available when a caller has already emitted its own
diagnostic. These APIs require x86_64 kernel privilege and port I/O access.
