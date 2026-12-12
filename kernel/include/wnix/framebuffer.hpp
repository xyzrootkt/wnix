#pragma once

#include <cstddef>
#include <cstdint>

namespace wnix {

/**
 * Describes an initialized Limine RGB framebuffer.
 * Pixel coordinates use a top-left origin and bytes are addressed through pitch.
 */
struct FramebufferInfo {
    std::uint32_t* address = nullptr;
    std::size_t width = 0;
    std::size_t height = 0;
    std::size_t pitch = 0;
    std::uint8_t bpp = 0;
    std::uint8_t red_mask_size = 0;
    std::uint8_t red_mask_shift = 0;
    std::uint8_t green_mask_size = 0;
    std::uint8_t green_mask_shift = 0;
    std::uint8_t blue_mask_size = 0;
    std::uint8_t blue_mask_shift = 0;
};

} // namespace wnix
