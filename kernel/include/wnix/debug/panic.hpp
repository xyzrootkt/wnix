#pragma once

#include <string_view>

#include <wnix/arch/x86_64/interrupts.hpp>
#include <wnix/arch/x86_64/serial.hpp>
#include <wnix/console.hpp>

namespace wnix::debug {

/** Disables interrupts and halts the CPU in a terminal state. */
[[noreturn]] inline void halt() noexcept {
    arch::x86_64::disable_interrupts();
    for (;;) {
        asm volatile("hlt");
    }
}

/** Writes a panic message to serial and console before disabling interrupts and halting. */
[[noreturn]] inline void panic(arch::x86_64::SerialPort& serial,
                               std::string_view message) noexcept {
    serial.writeln("KERNEL PANIC");
    serial.writeln(message);
    writeln("KERNEL PANIC");
    writeln(message);
    halt();
}

} // namespace wnix::debug
