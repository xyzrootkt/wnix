#include <wnix/arch/x86_64/interrupts.hpp>
#if defined(__x86_64__)
#include <wnix/arch/x86_64/port_io.hpp>
#include <wnix/arch/x86_64/serial.hpp>
#include <wnix/debug/panic.hpp>
#endif
#include <wnix/memory/page_allocator.hpp>
#include <wnix/vga_text.hpp>

#include <stddef.h>
#include <stdint.h>

static_assert(static_cast<uint8_t>(wnix::arch::x86_64::ExceptionVector::page_fault) == 14);
static_assert(offsetof(wnix::arch::x86_64::InterruptFrame, vector) == 15 * sizeof(uint64_t));
static_assert(sizeof(wnix::arch::x86_64::InterruptFrame) == 20 * sizeof(uint64_t));

#if defined(__x86_64__)
[[maybe_unused]] void compile_port_io_api() {
    const auto byte = wnix::arch::x86_64::in8(0x60);
    const auto word = wnix::arch::x86_64::in16(0x60);
    const auto dword = wnix::arch::x86_64::in32(0x60);
    wnix::arch::x86_64::out8(0x60, byte);
    wnix::arch::x86_64::out16(0x60, word);
    wnix::arch::x86_64::out32(0x60, dword);
    wnix::arch::x86_64::io_wait();
}

[[maybe_unused]] void compile_serial_api() {
    wnix::arch::x86_64::SerialPort serial;
    serial.initialize();
    serial.initialized();
    serial.write('x');
    serial.write("text");
    serial.writeln("line");
    serial.writeln();
    serial.write_hex(0x1234);
    serial.write_decimal(1234);
}
#endif

int main() {
    uint16_t cells[wnix::VgaTextMode::width * wnix::VgaTextMode::height] = {};
    wnix::VgaTextMode screen(cells);
    screen.clear();
    if (cells[0] !=
        wnix::VgaTextMode::make_cell(' ', wnix::VgaColor::light_gray, wnix::VgaColor::black)) {
        return 1;
    }
    if (!screen.put(79, 24, 'X', wnix::VgaColor::yellow) ||
        cells[wnix::VgaTextMode::width * wnix::VgaTextMode::height - 1] !=
            wnix::VgaTextMode::make_cell('X', wnix::VgaColor::yellow, wnix::VgaColor::black)) {
        return 2;
    }
    if (screen.put(80, 0, 'X') || screen.write(78, 0, "abc") != 2) {
        return 3;
    }

    uint8_t bitmap[2] = {};
    wnix::memory::PageAllocator allocator;
    constexpr uintptr_t base = 0x100000;
    constexpr uintptr_t page_size = wnix::memory::PageAllocator::page_size;

    if (!allocator.initialize(base, 12, bitmap, sizeof(bitmap)) ||
        !allocator.add_region(base + page_size, page_size * 8) ||
        !allocator.reserve_region(base + page_size * 3 + 10, 4)) {
        return 4;
    }
    if (allocator.page_count() != 12 || allocator.free_page_count() != 7) {
        return 5;
    }

    uintptr_t allocated = 0;
    if (!allocator.allocate(allocated) || allocated != base + page_size ||
        !allocator.release(allocated) || allocator.release(allocated) ||
        !allocator.allocate(allocated) || allocated != base + page_size) {
        return 6;
    }
    for (size_t i = 0; i < 6; ++i) {
        if (!allocator.allocate(allocated)) {
            return 7;
        }
    }
    if (allocator.allocate(allocated) || allocator.release(base + page_size * 12)) {
        return 8;
    }

    uint8_t too_small[1] = {};
    if (allocator.initialize(base, 12, too_small, sizeof(too_small))) {
        return 9;
    }
    return 0;
}
