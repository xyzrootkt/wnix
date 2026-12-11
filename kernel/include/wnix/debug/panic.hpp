#pragma once

#include <string_view>

#include <wnix/arch/x86_64/interrupts.hpp>
#include <wnix/arch/x86_64/serial.hpp>
#include <wnix/console.hpp>

namespace wnix::debug {

[[noreturn]] inline void halt() noexcept {
    arch::x86_64::disable_interrupts();
    for (;;) {
        asm volatile("hlt");
    }
}

[[noreturn]] inline void panic(arch::x86_64::SerialPort& serial,
                               std::string_view message) noexcept {
    serial.writeln("KERNEL PANIC");
    serial.writeln(message);
    writeln("KERNEL PANIC");
    writeln(message);
    halt();
}

} // namespace wnix::debug
