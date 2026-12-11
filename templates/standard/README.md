# @PROJECT_NAME_TITLE@

A freestanding x86_64 higher-half kernel with a Limine framebuffer console powered by Flanterm.

After the console is initialized, use the wnix output wrappers:

```cpp
wnix::write("Hello, ");
wnix::writeln("World!");
```

The template initializes the x86_64 IDT and legacy PIC during startup. IRQ lines remain masked
until explicitly enabled. Port I/O is available from
`<wnix/arch/x86_64/port_io.hpp>`:

```cpp
#include <cstdint>

#include <wnix/arch/x86_64/interrupts.hpp>
#include <wnix/arch/x86_64/port_io.hpp>

void keyboard_irq(wnix::arch::x86_64::InterruptFrame&) noexcept {
    const auto scancode = wnix::arch::x86_64::in8(0x60);
    (void)scancode;
}

void initialize_keyboard() {
    wnix::arch::x86_64::set_irq_handler(1, keyboard_irq);
    wnix::arch::x86_64::enable_irq(1);
}
```

```sh
wnix elf
wnix iso
```

Flanterm is bundled under BSD-2-Clause; see `wnix/third_party/flanterm/LICENSE`.
