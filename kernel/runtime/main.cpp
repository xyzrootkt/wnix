#include <wnix/limine.h>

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

__attribute__((used,
               section(".limine_requests"))) volatile limine_rsdp_request limine_rsdp_request = {
    .id = LIMINE_RSDP_REQUEST_ID, .revision = 0, .response = nullptr};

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

    kmain();
    asm volatile("cli");
    for (;;) {
        asm volatile("hlt");
    }
}

[[noreturn]] __attribute__((naked)) void _start() {
    asm volatile("cli\n\t"
                 "cld\n\t"
                 "mov %cr0, %rax\n\t"
                 "and $0xfffffffffffffffB, %rax\n\t"
                 "or $0x2, %rax\n\t"
                 "mov %rax, %cr0\n\t"
                 "mov %cr4, %rax\n\t"
                 "or $0x600, %rax\n\t"
                 "mov %rax, %cr4\n\t"
                 "fninit\n\t"
                 "andq $-16, %rsp\n\t"
                 "call wnix_runtime_start\n\t"
                 "1:\thlt\n\t"
                 "jmp 1b");
}
