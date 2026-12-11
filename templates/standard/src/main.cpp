#include <wnix/arch/x86_64/interrupts.hpp>
#include <wnix/console.hpp>
#include <wnix/limine.h>

#include <cstdint>

namespace {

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

[[noreturn]] void halt() {
    for (;;) {
        asm volatile("hlt");
    }
}

} // namespace

extern "C" void kmain() {
    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) {
        halt();
    }

    wnix::arch::x86_64::initialize_interrupts();

    const auto* response = framebuffer_request.response;
    if (response == nullptr || response->framebuffer_count == 0 ||
        response->framebuffers == nullptr) {
        halt();
    }

    const auto* framebuffer = response->framebuffers[0];
    if (framebuffer == nullptr || !wnix::initialize_console(*framebuffer)) {
        halt();
    }

    if (!wnix::writeln("@PROJECT_NAME_TITLE@ framebuffer console")) {
        halt();
    }

    wnix::arch::x86_64::enable_interrupts();

    for (;;) {
        asm volatile("hlt");
    }
}
