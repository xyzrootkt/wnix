# @PROJECT_NAME_TITLE@

A freestanding x86_64 higher-half kernel with a Limine framebuffer console powered by Flanterm.

After the console is initialized, use the wnix output wrappers:

```cpp
wnix::write("Hello, ");
wnix::writeln("World!");
wnix::write_hex(0xB8000);
wnix::writef("decimal=%u hex=%08x\n", 42U, 42U);
```

The template initializes COM1, the x86_64 IDT, and legacy PIC, registers a fatal handler for CPU
exceptions, and configures IRQ1 for keyboard text input. Exceptions report the vector,
error code, and instruction pointer to serial and, when available, the framebuffer; page faults
also report CR2. Panic messages are written to both outputs before halting. Run QEMU with
`-serial stdio` to view early boot diagnostics. The template initializes line-based input after
the interrupt runtime: `wnix::scanf(wnix::stdin, ...)` reads from the PS/2 keyboard, and
`wnix::scanf(wnix::serin, ...)` reads from COM1. Port I/O helpers are available from
`<wnix/arch/x86_64/port_io.hpp>`. The startup runtime initializes global C++ constructors before
calling `kmain`.

```sh
wnix elf
wnix iso
```

Flanterm is bundled under BSD-2-Clause; see `wnix/third_party/flanterm/LICENSE`.
