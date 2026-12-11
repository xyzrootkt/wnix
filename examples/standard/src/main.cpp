#include <wnix/arch/x86_64/interrupts.hpp>
#include <wnix/arch/x86_64/port_io.hpp>
#include <wnix/console.hpp>
#include <wnix/limine.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace {

using wnix::arch::x86_64::InterruptFrame;

__attribute__((
    used, section(".limine_requests_start"))) volatile uint64_t limine_requests_start_marker[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests"))) volatile uint64_t limine_base_revision[] =
    LIMINE_BASE_REVISION(3);

__attribute__((
    used, section(".limine_requests"))) volatile limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID, .revision = 0, .response = nullptr};

__attribute__((used,
               section(".limine_requests_end"))) volatile uint64_t limine_requests_end_marker[] =
    LIMINE_REQUESTS_END_MARKER;

volatile bool console_ready = false;
volatile bool keyboard_scancode_pending = false;
volatile std::uint8_t pending_keyboard_scancode = 0;

[[noreturn]] void halt() {
    wnix::arch::x86_64::disable_interrupts();
    for (;;) {
        asm volatile("hlt");
    }
}

bool write_hex(std::uint64_t value) {
    constexpr char digits[] = "0123456789abcdef";
    char text[16];
    for (std::size_t index = 0; index < sizeof(text); ++index) {
        const auto shift = static_cast<unsigned>((sizeof(text) - index - 1) * 4);
        text[index] = digits[(value >> shift) & 0xfU];
    }
    return wnix::write("0x") && wnix::write(std::string_view(text, sizeof(text)));
}

void exception_handler(InterruptFrame& frame) noexcept {
    if (console_ready) {
        wnix::write("Fatal CPU exception, vector ");
        write_hex(frame.vector);
        wnix::write(", error ");
        write_hex(frame.error_code);
        wnix::write(", RIP ");
        write_hex(frame.rip);
        wnix::writeln();
    }
    halt();
}

void keyboard_irq_handler(InterruptFrame&) noexcept {
    pending_keyboard_scancode = wnix::arch::x86_64::in8(0x60);
    keyboard_scancode_pending = true;
}

} // namespace

extern "C" void kmain() {
    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) {
        halt();
    }

    wnix::arch::x86_64::initialize_interrupts();

    for (std::uint8_t vector = 0; vector < wnix::arch::x86_64::exception_vector_count; ++vector) {
        if (!wnix::arch::x86_64::set_interrupt_handler(vector, exception_handler)) {
            halt();
        }
    }

    const auto* response = framebuffer_request.response;
    if (response == nullptr || response->framebuffer_count == 0 ||
        response->framebuffers == nullptr) {
        halt();
    }

    const auto* framebuffer = response->framebuffers[0];
    if (framebuffer == nullptr || !wnix::initialize_console(*framebuffer)) {
        halt();
    }

    console_ready = true;

    if (!wnix::writeln("Standard framebuffer console") ||
        !wnix::writeln("Press a key to see its PS/2 scancode.")) {
        halt();
    }

    if (!wnix::arch::x86_64::set_irq_handler(1, keyboard_irq_handler) ||
        !wnix::arch::x86_64::enable_irq(1)) {
        halt();
    }

    wnix::arch::x86_64::enable_interrupts();

    for (;;) {
        wnix::arch::x86_64::disable_interrupts();
        if (!keyboard_scancode_pending) {
            asm volatile("sti; hlt" : : : "memory");
            continue;
        }

        const auto scancode = pending_keyboard_scancode;
        keyboard_scancode_pending = false;
        wnix::arch::x86_64::enable_interrupts();

        if (!wnix::write("Keyboard scancode: ") || !write_hex(scancode) || !wnix::writeln()) {
            halt();
        }
    }
}
