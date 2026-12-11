#pragma once

#include <cstddef>
#include <cstdint>

namespace wnix::arch::x86_64 {

enum class ExceptionVector : std::uint8_t {
    divide_by_zero = 0,
    debug = 1,
    non_maskable_interrupt = 2,
    breakpoint = 3,
    overflow = 4,
    bound_range_exceeded = 5,
    invalid_opcode = 6,
    device_not_available = 7,
    double_fault = 8,
    coprocessor_segment_overrun = 9,
    invalid_tss = 10,
    segment_not_present = 11,
    stack_segment_fault = 12,
    general_protection_fault = 13,
    page_fault = 14,
    reserved_15 = 15,
    x87_floating_point = 16,
    alignment_check = 17,
    machine_check = 18,
    simd_floating_point = 19,
    virtualization = 20,
    control_protection = 21,
    reserved_22 = 22,
    reserved_23 = 23,
    reserved_24 = 24,
    reserved_25 = 25,
    reserved_26 = 26,
    reserved_27 = 27,
    hypervisor_injection = 28,
    vmm_communication = 29,
    security_exception = 30,
    reserved_31 = 31
};

inline constexpr std::uint8_t exception_vector_count = 32;
inline constexpr std::uint8_t irq_vector_base = 32;
inline constexpr std::uint8_t irq_count = 16;
inline constexpr std::uint8_t interrupt_vector_count = irq_vector_base + irq_count;

struct InterruptFrame {
    std::uint64_t r15;
    std::uint64_t r14;
    std::uint64_t r13;
    std::uint64_t r12;
    std::uint64_t r11;
    std::uint64_t r10;
    std::uint64_t r9;
    std::uint64_t r8;
    std::uint64_t rdi;
    std::uint64_t rsi;
    std::uint64_t rbp;
    std::uint64_t rdx;
    std::uint64_t rcx;
    std::uint64_t rbx;
    std::uint64_t rax;
    std::uint64_t vector;
    std::uint64_t error_code;
    std::uint64_t rip;
    std::uint64_t cs;
    std::uint64_t rflags;
};

static_assert(offsetof(InterruptFrame, vector) == 15 * sizeof(std::uint64_t));
static_assert(sizeof(InterruptFrame) == 20 * sizeof(std::uint64_t));

using InterruptHandler = void (*)(InterruptFrame&);

void initialize_interrupts() noexcept;
bool set_interrupt_handler(std::uint8_t vector, InterruptHandler handler) noexcept;
bool enable_irq(std::uint8_t irq) noexcept;
bool disable_irq(std::uint8_t irq) noexcept;
void enable_interrupts() noexcept;
void disable_interrupts() noexcept;

inline bool set_exception_handler(ExceptionVector vector, InterruptHandler handler) noexcept {
    return set_interrupt_handler(static_cast<std::uint8_t>(vector), handler);
}

inline bool set_irq_handler(std::uint8_t irq, InterruptHandler handler) noexcept {
    if (irq >= irq_count) {
        return false;
    }
    return set_interrupt_handler(static_cast<std::uint8_t>(irq_vector_base + irq), handler);
}

} // namespace wnix::arch::x86_64
