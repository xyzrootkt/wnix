# SDK APIs

Headers and runtime sources are provided by the installed wnix SDK. Generated projects contain no
copied `wnix/` directory and are configured by `wnix` with the SDK CMake and include paths. The
startup runtime runs global C++ constructors before calling `kmain`, but the SDK does not bundle a
full C++ standard library or automatically discover and reserve the kernel's physical memory.

The x86_64 startup entry initializes SSE support and enables the x87 FPU before running constructors.
This keeps freestanding C++ code valid immediately after Limine transfers control.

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

Direct framebuffer access and text RGB colors are available after initialization:

```cpp
wnix::FramebufferInfo fb;
if (wnix::framebuffer_info(fb)) {
    wnix::set_pixel(10, 10, 255, 128, 64);
    wnix::fill_rect(20, 20, 100, 40, 32, 64, 128);
}

wnix::set_foreground_rgb(255, 128, 64);
wnix::writeln("Custom foreground");
wnix::set_background_rgb(32, 64, 128);
wnix::writeln("Custom background");
wnix::reset_text_colors();
```

RGB text colors are mapped to the closest ANSI/Flanterm palette entry. Pixel coordinates and
rectangle bounds are clipped to the framebuffer. `clear_framebuffer(red, green, blue)` fills the
entire framebuffer with an RGB color.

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

`<wnix/memory/limine_memory_map.hpp>` adds
`wnix::memory::add_limine_usable_regions(allocator, response)`. Declare a Limine memory-map request
in your kernel:

```cpp
__attribute__((used, section(".limine_requests")))
volatile limine_memmap_request memory_map_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID, .revision = 0, .response = nullptr
};
```

After initializing the allocator, pass the response to the helper:

```cpp
if (memory_map_request.response == nullptr ||
    !wnix::memory::add_limine_usable_regions(pages, *memory_map_request.response)) {
    return;
}
```

It makes only fully contained pages from `LIMINE_MEMMAP_USABLE` entries available; other memory
types and partial boundary pages stay reserved after allocator initialization. The allocator's own
bitmap must still be reserved if it lies in a usable region.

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

## Virtual filesystems

`<wnix/fs/vfs.hpp>` provides a fixed-capacity in-memory filesystem for kernel startup and driver
interfaces:

```cpp
wnix::fs::VirtualFileSystem vfs;
vfs.initialize();
vfs.create_directory("/boot");
uint8_t buffer[512];
vfs.create_file("/boot/config", buffer, sizeof(buffer));
const int handle = vfs.open("/boot/config");
vfs.write(handle, reinterpret_cast<const uint8_t*>("x"), 1);
vfs.close(handle);
```

It supports 64 nodes, 16 open files, exact-path lookup, read, write, seek, and open/close.
Files use caller-owned storage and do not allocate.

## ACPI and PCI

`<wnix/acpi/acpi.hpp>` provides RSDP validation and RSDT/XSDT table lookup:

```cpp
wnix::acpi::AcpiContext acpi;
acpi.initialize(hhdm_address);
const auto* facp = acpi.find_table("FACP");
```

The header also exposes packed `Madt`, `Hpet`, and `enumerate_madt()` structures for APIC discovery:

```cpp
const auto* madt = acpi.madt();
wnix::acpi::MadtInfo info;
if (wnix::acpi::enumerate_madt(madt, info)) {
    for (size_t i = 0; i < info.processor_count; ++i) {
        serial.write_decimal(info.processor_apic_ids[i]);
    }
}
```

`<wnix/arch/x86_64/pci.hpp>` provides PCI configuration-port access and bounded enumeration across
256 buses. `enumerate_pci()` fills caller storage, and `pci_bar()` reads BAR0-BAR5.

## AHCI

`<wnix/storage/ahci.hpp>` provides AHCI HBA structures, controller enumeration, port activation,
and polling 28-bit LBA read/write commands:

```cpp
wnix::storage::AhciController ahci;
ahci.initialize(hba_virtual_address);

wnix::storage::AhciPort port;
if (ahci.port(0, port, command_list_address, received_fis_address,
              command_table_address)) {
    port.read_sectors(0, 1, sector_buffer);
}
```

The caller owns and maps command-list, received-FIS, command-table, and data-buffer memory.

## Timers

`<wnix/arch/x86_64/timer.hpp>` provides PIT and HPET timing helpers:

```cpp
wnix::arch::x86_64::PitTimer pit;
pit.initialize(1000);
pit.sleep(10);

wnix::arch::x86_64::HpetTimer hpet;
if (hpet.initialize(acpi.hpet())) {
    hpet.sleep(10);
}
```

PIT 0 is always available on legacy PC hardware. HPET uses the ACPI HPET base and requires the
caller to provide its mapped virtual address in the HPET ACPI GAS.
