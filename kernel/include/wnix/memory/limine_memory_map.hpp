#pragma once

#include <wnix/limine.h>
#include <wnix/memory/page_allocator.hpp>

#include <stdint.h>

namespace wnix::memory {

/**
 * Adds only usable Limine memory-map regions that intersect the allocator range.
 * Partial boundary pages remain reserved.
 */
inline bool add_limine_usable_regions(PageAllocator& allocator,
                                      const limine_memmap_response& memory_map) noexcept {
    if (!allocator.initialized() || memory_map.entry_count == 0 || memory_map.entries == nullptr) {
        return false;
    }

    for (uint64_t index = 0; index < memory_map.entry_count; ++index) {
        const auto* entry = memory_map.entries[index];
        if (entry == nullptr) {
            return false;
        }

        const uintptr_t base = static_cast<uintptr_t>(entry->base);
        const uintptr_t length = static_cast<uintptr_t>(entry->length);
        if (static_cast<uint64_t>(base) != entry->base ||
            static_cast<uint64_t>(length) != entry->length || length > UINTPTR_MAX - base) {
            return false;
        }
    }

    const uintptr_t allocator_base = allocator.physical_base();
    const uintptr_t allocator_end = allocator_base + allocator.size_bytes();

    for (uint64_t index = 0; index < memory_map.entry_count; ++index) {
        const auto& entry = *memory_map.entries[index];
        if (entry.type != LIMINE_MEMMAP_USABLE || entry.length == 0) {
            continue;
        }

        const uintptr_t entry_base = static_cast<uintptr_t>(entry.base);
        const uintptr_t entry_end = entry_base + static_cast<uintptr_t>(entry.length);
        uintptr_t region_base = entry_base > allocator_base ? entry_base : allocator_base;
        uintptr_t region_end = entry_end < allocator_end ? entry_end : allocator_end;
        if (region_base >= region_end) {
            continue;
        }

        const uintptr_t remainder = region_base % PageAllocator::page_size;
        if (remainder != 0) {
            const uintptr_t advance = PageAllocator::page_size - remainder;
            if (region_base > UINTPTR_MAX - advance) {
                continue;
            }
            region_base += advance;
        }
        region_end -= region_end % PageAllocator::page_size;

        if (region_base < region_end &&
            !allocator.add_region(region_base, static_cast<size_t>(region_end - region_base))) {
            return false;
        }
    }

    return true;
}

} // namespace wnix::memory
