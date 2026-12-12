#pragma once

#include <stddef.h>
#include <stdint.h>

namespace wnix {

enum class VgaColor : uint8_t {
    black = 0,
    blue = 1,
    green = 2,
    cyan = 3,
    red = 4,
    magenta = 5,
    brown = 6,
    light_gray = 7,
    dark_gray = 8,
    light_blue = 9,
    light_green = 10,
    light_cyan = 11,
    light_red = 12,
    light_magenta = 13,
    yellow = 14,
    white = 15
};

/** Direct writer for the legacy VGA text framebuffer at physical address 0xB8000. */
class VgaTextMode {
  public:
    static constexpr size_t width = 80;
    static constexpr size_t height = 25;

    explicit constexpr VgaTextMode(
        volatile uint16_t* buffer = reinterpret_cast<volatile uint16_t*>(0xB8000)) noexcept
        : buffer_(buffer) {}

    void clear(VgaColor foreground = VgaColor::light_gray,
               VgaColor background = VgaColor::black) noexcept {
        const uint16_t cell = make_cell(' ', foreground, background);
        for (size_t i = 0; i < width * height; ++i) {
            buffer_[i] = cell;
        }
    }

    bool put(size_t column, size_t row, char character, VgaColor foreground = VgaColor::light_gray,
             VgaColor background = VgaColor::black) noexcept {
        if (column >= width || row >= height) {
            return false;
        }

        buffer_[row * width + column] = make_cell(character, foreground, background);
        return true;
    }

    size_t write(size_t column, size_t row, const char* text,
                 VgaColor foreground = VgaColor::light_gray,
                 VgaColor background = VgaColor::black) noexcept {
        if (column >= width || row >= height || text == nullptr) {
            return 0;
        }

        size_t written = 0;
        while (text[written] != '\0' && column + written < width) {
            put(column + written, row, text[written], foreground, background);
            ++written;
        }
        return written;
    }

    static constexpr uint16_t make_cell(char character, VgaColor foreground,
                                        VgaColor background) noexcept {
        const auto foreground_value = static_cast<uint8_t>(foreground);
        const auto background_value = static_cast<uint8_t>(background);
        const uint8_t attribute =
            static_cast<uint8_t>((background_value << 4U) | (foreground_value & 0x0FU));
        return static_cast<uint16_t>(static_cast<uint8_t>(character) |
                                     (static_cast<uint16_t>(attribute) << 8U));
    }

  private:
    volatile uint16_t* buffer_;
};

} // namespace wnix
