#include <wnix/acpi/acpi.hpp>
#include <wnix/arch/x86_64/interrupts.hpp>
#include <wnix/arch/x86_64/pci.hpp>
#include <wnix/arch/x86_64/port_io.hpp>
#include <wnix/arch/x86_64/timer.hpp>
#include <wnix/console.hpp>
#include <wnix/debug/panic.hpp>
#include <wnix/fs/vfs.hpp>
#include <wnix/limine.h>
#include <wnix/memory/limine_memory_map.hpp>
#include <wnix/memory/page_allocator.hpp>
#include <wnix/storage/ahci.hpp>
#include <wnix/version.hpp>

#include <cstdint>

extern "C" volatile uint64_t limine_base_revision[];

namespace {

using wnix::arch::x86_64::InterruptFrame;
wnix::arch::x86_64::SerialPort serial;

__attribute__((
    used, section(".limine_requests"))) volatile limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID, .revision = 0, .response = nullptr};

volatile bool console_ready = false;

void exception_handler(InterruptFrame& frame) noexcept {
    std::uint64_t fault_address = 0;
    const bool page_fault =
        frame.vector == static_cast<std::uint64_t>(wnix::arch::x86_64::ExceptionVector::page_fault);
    if (page_fault) {
        asm volatile("mov %%cr2, %0" : "=r"(fault_address));
    }

    serial.write("Fatal CPU exception: vector ");
    serial.write_decimal(frame.vector);
    serial.write(", error ");
    serial.write_decimal(frame.error_code);
    serial.write(", RIP ");
    serial.write_hex(frame.rip);
    if (page_fault) {
        serial.write(", CR2 ");
        serial.write_hex(fault_address);
    }
    serial.writeln();

    if (console_ready) {
        wnix::writef("Fatal CPU exception: vector %llu, error %llu, RIP %08llx\n",
                     static_cast<unsigned long long>(frame.vector),
                     static_cast<unsigned long long>(frame.error_code),
                     static_cast<unsigned long long>(frame.rip));
        if (page_fault) {
            wnix::write("Page-fault address: ");
            wnix::write_hex(fault_address);
            wnix::writeln();
        }
    }
    wnix::debug::halt();
}

} // namespace

extern "C" void kmain() {
    serial.initialize();
    serial.writeln("wnix kernel booting");
    serial.write("WNIX Kernel version: ");
    serial.writeln(wnix::VERSION);

    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) {
        wnix::debug::panic(serial, "Limine base revision is unsupported");
    }

    wnix::arch::x86_64::initialize_interrupts();

    for (std::uint8_t vector = 0; vector < wnix::arch::x86_64::exception_vector_count; ++vector) {
        if (!wnix::arch::x86_64::set_interrupt_handler(vector, exception_handler)) {
            wnix::debug::panic(serial, "Failed to register CPU exception handler");
        }
    }

    const auto* response = framebuffer_request.response;
    if (response == nullptr || response->framebuffer_count == 0 ||
        response->framebuffers == nullptr) {
        wnix::debug::panic(serial, "Limine did not provide a framebuffer");
    }

    const auto* framebuffer = response->framebuffers[0];
    if (framebuffer == nullptr || !wnix::initialize_console(*framebuffer)) {
        wnix::debug::panic(serial, "Failed to initialize framebuffer console");
    }

    console_ready = true;
    serial.writeln("Framebuffer console initialized");

    wnix::set_foreground_rgb(255, 128, 64);
    wnix::fill_rect(20, 20, 64, 16, 32, 64, 128);
    wnix::writef("WNIX Kernel version: %s\r\n", wnix::VERSION);
    wnix::writeln("@PROJECT_NAME_TITLE@");
    wnix::reset_text_colors();

    if (!wnix::writeln("@PROJECT_NAME_TITLE@ framebuffer console") ||
        !wnix::writeln("Enter values using the keyboard or COM1 serial input.")) {
        wnix::debug::panic(serial, "Failed to write to framebuffer console");
    }

    if (!wnix::initialize_input()) {
        wnix::debug::panic(serial, "Failed to initialize keyboard and serial input");
    }

    wnix::arch::x86_64::enable_interrupts();

    for (;;) {
        unsigned int value = 0;
        wnix::write("Enter an unsigned integer using the keyboard: ");
        serial.writeln("Enter an unsigned integer using the keyboard:");
        if (wnix::scanf(wnix::stdin, "%u", &value) != 1) {
            wnix::writeln("Input did not match an unsigned integer.");
            continue;
        }
        wnix::write("You entered: ");
        wnix::write_decimal(value);
        wnix::writeln();
        serial.write("You entered: ");
        serial.write_decimal(value);
        serial.writeln();

        wnix::write("Enter an unsigned integer using COM1: ");
        serial.writeln("Enter an unsigned integer using COM1:");
        if (wnix::scanf(wnix::serin, "%u", &value) != 1) {
            wnix::writeln("Input did not match an unsigned integer.");
            continue;
        }
        wnix::write("You entered: ");
        wnix::write_decimal(value);
        wnix::writeln();
        serial.write("You entered: ");
        serial.write_decimal(value);
        serial.writeln();
    }
}
