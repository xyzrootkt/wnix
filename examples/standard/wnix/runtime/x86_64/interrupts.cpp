#include <wnix/arch/x86_64/interrupts.hpp>
#include <wnix/arch/x86_64/port_io.hpp>

#include <cstddef>
#include <cstdint>

namespace wnix::arch::x86_64 {
namespace {

struct IdtEntry {
    std::uint16_t offset_low;
    std::uint16_t selector;
    std::uint8_t ist;
    std::uint8_t attributes;
    std::uint16_t offset_middle;
    std::uint32_t offset_high;
    std::uint32_t reserved;
} __attribute__((packed));

struct IdtDescriptor {
    std::uint16_t limit;
    std::uint64_t base;
} __attribute__((packed));

static_assert(sizeof(IdtEntry) == 16);
static_assert(sizeof(IdtDescriptor) == 10);

IdtEntry idt[interrupt_vector_count]{};
InterruptHandler handlers[interrupt_vector_count]{};
std::uint16_t pic_mask = 0xffff;
bool interrupts_initialized = false;

extern "C" std::uintptr_t wnix_isr_stub_table[];

bool interrupts_were_enabled() noexcept {
    std::uint64_t flags;
    asm volatile("pushfq; popq %0" : "=r"(flags) : : "memory");
    return (flags & (1U << 9U)) != 0;
}

void restore_interrupt_state(bool was_enabled) noexcept {
    if (was_enabled) {
        enable_interrupts();
    }
}

void write_pic_masks() noexcept {
    out8(0x21, static_cast<std::uint8_t>(pic_mask));
    out8(0xa1, static_cast<std::uint8_t>(pic_mask >> 8U));
}

void remap_pic() noexcept {
    out8(0x21, 0xff);
    out8(0xa1, 0xff);

    out8(0x20, 0x11);
    io_wait();
    out8(0xa0, 0x11);
    io_wait();
    out8(0x21, irq_vector_base);
    io_wait();
    out8(0xa1, irq_vector_base + 8U);
    io_wait();
    out8(0x21, 0x04);
    io_wait();
    out8(0xa1, 0x02);
    io_wait();
    out8(0x21, 0x01);
    io_wait();
    out8(0xa1, 0x01);
    io_wait();

    pic_mask = 0xffff;
    write_pic_masks();
}

void set_idt_entry(std::size_t vector, std::uint16_t selector) noexcept {
    const auto address = static_cast<std::uint64_t>(wnix_isr_stub_table[vector]);
    idt[vector] = {.offset_low = static_cast<std::uint16_t>(address),
                   .selector = selector,
                   .ist = 0,
                   .attributes = 0x8e,
                   .offset_middle = static_cast<std::uint16_t>(address >> 16U),
                   .offset_high = static_cast<std::uint32_t>(address >> 32U),
                   .reserved = 0};
}

void initialize_fpu() noexcept {
    std::uint64_t cr0;
    asm volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 &= ~((std::uint64_t{1} << 2U) | (std::uint64_t{1} << 3U));
    cr0 |= (std::uint64_t{1} << 1U) | (std::uint64_t{1} << 5U);
    asm volatile("mov %0, %%cr0" : : "r"(cr0) : "memory");

    std::uint64_t cr4;
    asm volatile("mov %%cr4, %0" : "=r"(cr4));
    cr4 |= (std::uint64_t{1} << 9U) | (std::uint64_t{1} << 10U);
    asm volatile("mov %0, %%cr4" : : "r"(cr4) : "memory");

    constexpr std::uint32_t default_mxcsr = 0x1f80;
    asm volatile("fninit; ldmxcsr %0" : : "m"(default_mxcsr) : "memory");
}

[[noreturn]] void halt_cpu() noexcept {
    disable_interrupts();
    for (;;) {
        asm volatile("hlt");
    }
}

} // namespace

void initialize_interrupts() noexcept {
    const bool was_enabled = interrupts_were_enabled();
    disable_interrupts();

    initialize_fpu();

    std::uint16_t code_segment;
    asm volatile("mov %%cs, %0" : "=r"(code_segment));
    for (std::size_t vector = 0; vector < interrupt_vector_count; ++vector) {
        set_idt_entry(vector, code_segment);
    }

    remap_pic();

    const IdtDescriptor descriptor = {
        .limit = static_cast<std::uint16_t>(sizeof(idt) - 1U),
        .base = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(idt))};
    asm volatile("lidt %0" : : "m"(descriptor) : "memory");
    interrupts_initialized = true;

    restore_interrupt_state(was_enabled);
}

bool set_interrupt_handler(std::uint8_t vector, InterruptHandler handler) noexcept {
    if (vector >= interrupt_vector_count) {
        return false;
    }
    const bool was_enabled = interrupts_were_enabled();
    disable_interrupts();
    handlers[vector] = handler;
    restore_interrupt_state(was_enabled);
    return true;
}

bool enable_irq(std::uint8_t irq) noexcept {
    if (!interrupts_initialized || irq >= irq_count) {
        return false;
    }
    const bool was_enabled = interrupts_were_enabled();
    disable_interrupts();

    pic_mask &= static_cast<std::uint16_t>(~(std::uint16_t{1} << irq));
    if (irq >= 8) {
        pic_mask &= static_cast<std::uint16_t>(~(std::uint16_t{1} << 2U));
    }
    write_pic_masks();

    restore_interrupt_state(was_enabled);
    return true;
}

bool disable_irq(std::uint8_t irq) noexcept {
    if (!interrupts_initialized || irq >= irq_count) {
        return false;
    }
    const bool was_enabled = interrupts_were_enabled();
    disable_interrupts();

    pic_mask |= static_cast<std::uint16_t>(std::uint16_t{1} << irq);
    if ((pic_mask & 0xff00U) == 0xff00U) {
        pic_mask |= std::uint16_t{1} << 2U;
    }
    write_pic_masks();

    restore_interrupt_state(was_enabled);
    return true;
}

void enable_interrupts() noexcept {
    asm volatile("sti" : : : "memory");
}

void disable_interrupts() noexcept {
    asm volatile("cli" : : : "memory");
}

} // namespace wnix::arch::x86_64

extern "C" void wnix_interrupt_dispatch(wnix::arch::x86_64::InterruptFrame* frame) noexcept {
    using namespace wnix::arch::x86_64;
    if (frame == nullptr || frame->vector >= interrupt_vector_count) {
        halt_cpu();
    }

    const auto vector = static_cast<std::size_t>(frame->vector);
    const auto handler = handlers[vector];
    if (vector < exception_vector_count) {
        if (handler == nullptr) {
            halt_cpu();
        }
        handler(*frame);
        return;
    }

    if (handler != nullptr) {
        handler(*frame);
    }
    if (vector >= irq_vector_base + 8U) {
        out8(0xa0, 0x20);
    }
    out8(0x20, 0x20);
}
