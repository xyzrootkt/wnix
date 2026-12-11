# Standard

A freestanding x86_64 higher-half kernel with a Limine framebuffer console powered by Flanterm.

After the console is initialized, use the wnix output wrappers:

```cpp
wnix::write("Hello, ");
wnix::writeln("World!");
```

The template initializes the x86_64 IDT and legacy PIC, registers a fatal handler for CPU
exceptions, and enables IRQ1 for a basic PS/2 keyboard example. Exceptions report the vector,
error code, and instruction pointer before halting. The keyboard handler reads port `0x60` and
passes the scancode to the main loop for display. It keeps only one pending scancode, so rapid
input may be coalesced. Port I/O helpers are available from
`<wnix/arch/x86_64/port_io.hpp>`.

```sh
wnix elf
wnix iso
```

Flanterm is bundled under BSD-2-Clause; see `wnix/third_party/flanterm/LICENSE`.
