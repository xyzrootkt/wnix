#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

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
bool write_hex(std::uint64_t value, bool prefix = true);
bool write_decimal(std::uint64_t value);
bool writef(const char* format, ...);
bool writeln(std::string_view text);
bool writeln();
bool flush();
bool clear();
bool set_foreground_color(ConsoleColor color, bool bright = false);
bool set_background_color(ConsoleColor color, bool bright = false);
bool reset_text_colors();
bool dimensions(std::size_t& columns, std::size_t& rows);

} // namespace wnix
