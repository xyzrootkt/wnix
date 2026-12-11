#include "wnix/console.hpp"
#include <wnix/limine.h>
#include <wnix/version.hpp>

using InitFunction = void (*)();

extern "C" {

__attribute__((
    used, section(".limine_requests_start"))) volatile uint64_t limine_requests_start_marker[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests"))) volatile uint64_t limine_base_revision[] =
    LIMINE_BASE_REVISION(3);

__attribute__((used,
               section(".limine_requests_end"))) volatile uint64_t limine_requests_end_marker[] =
    LIMINE_REQUESTS_END_MARKER;

extern InitFunction __preinit_array_start[];
extern InitFunction __preinit_array_end[];
extern InitFunction __init_array_start[];
extern InitFunction __init_array_end[];

void kmain();
[[noreturn]] void wnix_runtime_start();
[[noreturn]] __attribute__((naked)) void _start();
}

[[noreturn]] void wnix_runtime_start() {
    for (InitFunction* initializer = __preinit_array_start; initializer != __preinit_array_end;
         ++initializer) {
        (*initializer)();
    }

    for (InitFunction* initializer = __init_array_start; initializer != __init_array_end;
         ++initializer) {
        (*initializer)();
    }

    wnix::writef("WNIX Version: %d", wnix::VERSION);

    kmain();
    asm volatile("cli");
    for (;;) {
        asm volatile("hlt");
    }
}

[[noreturn]] __attribute__((naked)) void _start() {
    asm volatile("cli\n\tcld\n\tandq $-16, %rsp\n\tcall wnix_runtime_start\n\t1:\thlt\n\tjmp 1b");
}
