#include <wnix/console.hpp>
#if defined(__x86_64__)
#include <wnix/arch/x86_64/interrupts.hpp>
#endif

#include <flanterm.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

struct flanterm_context {};

namespace wnix::detail {
extern flanterm_context* console_context;
using FramebufferInfo = wnix::FramebufferInfo;
extern FramebufferInfo framebuffer_info_value;
int scan_buffer(const char* input, const char* format, ...);
} // namespace wnix::detail

namespace {

flanterm_context test_context;
std::string output;

bool matches(std::string_view expected) {
    const bool match = output == expected;
    output.clear();
    return match;
}

} // namespace

namespace wnix::detail {

flanterm_context* console_context = nullptr;
FramebufferInfo framebuffer_info_value;

} // namespace wnix::detail

#if defined(__x86_64__)
namespace wnix::arch::x86_64 {

bool set_interrupt_handler(std::uint8_t, InterruptHandler) noexcept {
    return false;
}

bool enable_irq(std::uint8_t) noexcept {
    return false;
}

void disable_interrupts() noexcept {}

void enable_interrupts() noexcept {}

} // namespace wnix::arch::x86_64
#endif

extern "C" void flanterm_write(flanterm_context*, const char* text, std::size_t count) {
    output.append(text, count);
}

extern "C" void flanterm_flush(flanterm_context*) {}

extern "C" void flanterm_get_dimensions(flanterm_context*, std::size_t* columns,
                                        std::size_t* rows) {
    *columns = 80;
    *rows = 25;
}

extern "C" void flanterm_set_text_fg(flanterm_context*, std::size_t, bool) {}

extern "C" void flanterm_set_text_bg(flanterm_context*, std::size_t, bool) {}

extern "C" void flanterm_reset_text_fg(flanterm_context*) {}

extern "C" void flanterm_reset_text_bg(flanterm_context*) {}

extern "C" void flanterm_clear(flanterm_context*, bool) {}

int main() {
    wnix::detail::console_context = &test_context;

    std::uint32_t framebuffer[2 * 3] = {};
    wnix::detail::framebuffer_info_value = {
        framebuffer, 3, 2, 3 * sizeof(std::uint32_t), 32, 8, 16, 8, 8, 8, 0};
    wnix::FramebufferInfo info;
    if (!wnix::framebuffer_info(info) || info.width != 3 || info.height != 2 ||
        !wnix::set_pixel(1, 1, 255, 128, 64) ||
        framebuffer[1 + 1 * 3] != ((255U << 16U) | (128U << 8U) | 64U) ||
        !wnix::fill_rect(0, 0, 2, 1, 10, 20, 30) ||
        framebuffer[0] != ((10U << 16U) | (20U << 8U) | 30U) ||
        framebuffer[1] != ((10U << 16U) | (20U << 8U) | 30U) || !wnix::clear_framebuffer(0, 0, 0)) {
        return 13;
    }

    if (!wnix::write_hex(0) || !matches("0x0")) {
        return 1;
    }
    if (!wnix::write_hex(0xfedc, false) || !matches("fedc")) {
        return 2;
    }
    if (!wnix::write_decimal(18446744073709551615ULL) || !matches("18446744073709551615")) {
        return 3;
    }
    if (!wnix::writef("i=%06lld u=%zu x=%08x o=%o p=%p s=%5s c=%c %%\n", -42LL,
                      static_cast<std::size_t>(7), 0x2aU, 17U,
                      reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x1234)), "ok", 'A') ||
        !matches("i=-00042 u=7 x=0000002a o=21 p=0x1234 s=   ok c=A %\r\n")) {
        return 4;
    }
    if (!wnix::writef("max=%llu", 18446744073709551615ULL) ||
        !matches("max=18446744073709551615")) {
        return 5;
    }
    if (!wnix::writeln("line") || !matches("line\r\n")) {
        return 6;
    }
    if (wnix::writef("prefix %q", 1) || !matches("prefix ")) {
        return 7;
    }
    if (wnix::writef("%") || !matches("")) {
        return 8;
    }
    wnix::detail::console_context = nullptr;
    if (wnix::writef("")) {
        return 9;
    }
#if defined(__x86_64__)
    int input = 0;
    if (wnix::scanf("%d", &input) != -1) {
        return 10;
    }

    int signed_value = 0;
    unsigned int hex_value = 0;
    char word[8] = {};
    char character = '\0';
    if (wnix::detail::scan_buffer("-42 0x2a kernel Z", "%d %x %7s %c", &signed_value, &hex_value,
                                  word, &character) != 4 ||
        signed_value != -42 || hex_value != 42 || std::string_view(word) != "kernel" ||
        character != 'Z') {
        return 11;
    }

    char unbounded[8] = {};
    if (wnix::detail::scan_buffer("unsafe", "%s", unbounded) != 0) {
        return 12;
    }
#endif
    return 0;
}
