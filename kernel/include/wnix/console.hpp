#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include <wnix/framebuffer.hpp>
#include <wnix/limine.h>

namespace wnix {

enum class ConsoleColor : std::uint8_t { black, red, green, brown, blue, magenta, cyan, grey };
enum class InputSource : std::uint8_t { keyboard, serial };

inline constexpr InputSource stdin = InputSource::keyboard;
inline constexpr InputSource serin = InputSource::serial;

[[nodiscard]] bool initialize_console(const limine_framebuffer& framebuffer);
[[nodiscard]] bool initialize_input() noexcept;
int scanf(const char* format, ...);
int scanf(InputSource source, const char* format, ...);
bool write(std::string_view text);
bool write(char character);
/** Writes an unsigned hexadecimal value. */
bool write_hex(std::uint64_t value, bool prefix = true);
bool write_decimal(std::uint64_t value);
bool writef(const char* format, ...);
bool writeln(std::string_view text);
bool writeln();
bool flush();
/** Clears the console without clearing direct framebuffer pixels. */
bool clear();
bool set_foreground_color(ConsoleColor color, bool bright = false);
bool set_background_color(ConsoleColor color, bool bright = false);
bool set_foreground_rgb(std::uint8_t red, std::uint8_t green, std::uint8_t blue);
bool set_background_rgb(std::uint8_t red, std::uint8_t green, std::uint8_t blue);
bool reset_text_colors();
bool dimensions(std::size_t& columns, std::size_t& rows);
/** Copies the initialized framebuffer geometry and mask layout. */
bool framebuffer_info(FramebufferInfo& info) noexcept;
/** Sets one 24-bit RGB pixel; returns false for an out-of-bounds coordinate. */
bool set_pixel(std::size_t x, std::size_t y, std::uint8_t red, std::uint8_t green,
               std::uint8_t blue) noexcept;
/** Fills a rectangle; coordinates and size are clipped to the framebuffer. */
bool fill_rect(std::size_t x, std::size_t y, std::size_t width, std::size_t height,
               std::uint8_t red, std::uint8_t green, std::uint8_t blue) noexcept;
/** Fills every pixel with one 24-bit RGB color. */
bool clear_framebuffer(std::uint8_t red, std::uint8_t green, std::uint8_t blue) noexcept;

} // namespace wnix
