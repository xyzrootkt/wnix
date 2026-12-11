#include <wnix/memory/page_allocator.hpp>
#include <wnix/vga_text.hpp>

#include <stddef.h>
#include <stdint.h>

int main() {
    uint16_t cells[wnix::VgaTextMode::width * wnix::VgaTextMode::height] = {};
    wnix::VgaTextMode screen(cells);
    screen.clear();
    if (cells[0] != wnix::VgaTextMode::make_cell(
            ' ', wnix::VgaColor::light_gray, wnix::VgaColor::black)) {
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
