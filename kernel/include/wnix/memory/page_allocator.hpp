#pragma once

#include <stddef.h>
#include <stdint.h>

namespace wnix::memory {

class PageAllocator {
  public:
    /** Physical page size managed by this allocator. */
    static constexpr uintptr_t page_size = 4096;

    /**
     * Initializes a caller-owned bitmap for a contiguous physical address range.
     * All pages begin as used until added regions make them available.
     */
    bool initialize(uintptr_t physical_base, size_t page_count, uint8_t* bitmap,
                    size_t bitmap_size) noexcept {
        if (physical_base % page_size != 0 || page_count == 0 || bitmap == nullptr) {
            return false;
        }

        const size_t required_size = page_count / 8 + (page_count % 8 != 0 ? 1 : 0);
        if (bitmap_size < required_size || page_count > (UINTPTR_MAX - physical_base) / page_size) {
            return false;
        }

        physical_base_ = physical_base;
        page_count_ = page_count;
        bitmap_ = bitmap;

        for (size_t i = 0; i < required_size; ++i) {
            bitmap_[i] = 0xFFU;
        }
        return true;
    }

    bool add_region(uintptr_t physical_base, size_t size) noexcept {
        size_t first_page = 0;
        size_t end_page = 0;
        if (!get_page_range(physical_base, size, true, first_page, end_page)) {
            return false;
        }

        for (size_t page = first_page; page < end_page; ++page) {
            set_page(page, false);
        }
        return true;
    }

    bool reserve_region(uintptr_t physical_base, size_t size) noexcept {
        size_t first_page = 0;
        size_t end_page = 0;
        if (!get_page_range(physical_base, size, false, first_page, end_page)) {
            return false;
        }

        for (size_t page = first_page; page < end_page; ++page) {
            set_page(page, true);
        }
        return true;
    }

    bool allocate(uintptr_t& physical_address) noexcept {
        for (size_t page = 0; page < page_count_; ++page) {
            if (!page_is_used(page)) {
                set_page(page, true);
                physical_address = physical_base_ + page * page_size;
                return true;
            }
        }
        return false;
    }

    bool release(uintptr_t physical_address) noexcept {
        if (physical_address < physical_base_ || physical_address % page_size != 0) {
            return false;
        }

        const uintptr_t offset = physical_address - physical_base_;
        const size_t page = static_cast<size_t>(offset / page_size);
        if (page >= page_count_ || !page_is_used(page)) {
            return false;
        }

        set_page(page, false);
        return true;
    }

    size_t page_count() const noexcept {
        return page_count_;
    }

    bool initialized() const noexcept {
        return bitmap_ != nullptr;
    }

    uintptr_t physical_base() const noexcept {
        return physical_base_;
    }

    size_t size_bytes() const noexcept {
        return page_count_ * page_size;
    }

    size_t free_page_count() const noexcept {
        size_t free_pages = 0;
        for (size_t page = 0; page < page_count_; ++page) {
            if (!page_is_used(page)) {
                ++free_pages;
            }
        }
        return free_pages;
    }

  private:
    bool get_page_range(uintptr_t physical_base, size_t size, bool include_partial_pages,
                        size_t& first_page, size_t& end_page) const noexcept {
        if (bitmap_ == nullptr || size == 0 || size > UINTPTR_MAX - physical_base) {
            return false;
        }

        const uintptr_t region_end = physical_base + size;
        const uintptr_t allocator_end = physical_base_ + page_count_ * page_size;
        if (physical_base < physical_base_ || region_end > allocator_end) {
            return false;
        }

        const uintptr_t start_offset = physical_base - physical_base_;
        const uintptr_t end_offset = region_end - physical_base_;
        const uintptr_t first = include_partial_pages ? start_offset / page_size +
                                                            (start_offset % page_size != 0 ? 1 : 0)
                                                      : start_offset / page_size;
        const uintptr_t end = include_partial_pages
                                  ? end_offset / page_size
                                  : end_offset / page_size + (end_offset % page_size != 0 ? 1 : 0);

        first_page = static_cast<size_t>(first);
        end_page = static_cast<size_t>(end);
        return first_page < end_page;
    }

    bool page_is_used(size_t page) const noexcept {
        const size_t byte = page / 8;
        const uint8_t mask = static_cast<uint8_t>(1U << (page % 8));
        return (bitmap_[byte] & mask) != 0;
    }

    void set_page(size_t page, bool used) noexcept {
        const size_t byte = page / 8;
        const uint8_t mask = static_cast<uint8_t>(1U << (page % 8));
        if (used) {
            bitmap_[byte] = static_cast<uint8_t>(bitmap_[byte] | mask);
        } else {
            bitmap_[byte] = static_cast<uint8_t>(bitmap_[byte] & ~mask);
        }
    }

    uintptr_t physical_base_ = 0;
    size_t page_count_ = 0;
    uint8_t* bitmap_ = nullptr;
};

} // namespace wnix::memory
