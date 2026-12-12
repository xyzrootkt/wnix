#include <cstddef>
#include <cstdint>

#include <wnix/framebuffer.hpp>
#include <wnix/limine.h>

#include <flanterm.h>
#include <flanterm_backends/fb.h>

namespace wnix::detail {

flanterm_context* console_context = nullptr;
wnix::FramebufferInfo framebuffer_info_value;

} // namespace wnix::detail

namespace wnix {

bool initialize_console(const limine_framebuffer& framebuffer) {
    if (detail::console_context != nullptr || framebuffer.address == nullptr ||
        framebuffer.memory_model != LIMINE_FRAMEBUFFER_RGB || framebuffer.bpp != 32) {
        return false;
    }

    detail::console_context = flanterm_fb_init(
        nullptr, nullptr, static_cast<std::uint32_t*>(framebuffer.address),
        static_cast<std::size_t>(framebuffer.width), static_cast<std::size_t>(framebuffer.height),
        static_cast<std::size_t>(framebuffer.pitch), framebuffer.red_mask_size,
        framebuffer.red_mask_shift, framebuffer.green_mask_size, framebuffer.green_mask_shift,
        framebuffer.blue_mask_size, framebuffer.blue_mask_shift, nullptr, nullptr, nullptr, nullptr,
        nullptr, nullptr, nullptr, nullptr, 0, 0, 1, 0, 0, 0, FLANTERM_FB_ROTATE_0, true);
    if (detail::console_context == nullptr) {
        return false;
    }
    detail::framebuffer_info_value = {static_cast<std::uint32_t*>(framebuffer.address),
                                      static_cast<std::size_t>(framebuffer.width),
                                      static_cast<std::size_t>(framebuffer.height),
                                      static_cast<std::size_t>(framebuffer.pitch),
                                      static_cast<std::uint8_t>(framebuffer.bpp),
                                      framebuffer.red_mask_size,
                                      framebuffer.red_mask_shift,
                                      framebuffer.green_mask_size,
                                      framebuffer.green_mask_shift,
                                      framebuffer.blue_mask_size,
                                      framebuffer.blue_mask_shift};
    return true;
}

} // namespace wnix
