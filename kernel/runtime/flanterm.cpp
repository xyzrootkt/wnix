#include <wnix/console.hpp>

#include <flanterm.h>

namespace {

bool valid_color(wnix::ConsoleColor color) {
    return static_cast<std::uint8_t>(color) <= static_cast<std::uint8_t>(wnix::ConsoleColor::grey);
}

} // namespace

namespace wnix::detail {

extern flanterm_context* console_context;

} // namespace wnix::detail

namespace wnix {

bool write(std::string_view text) {
    if (detail::console_context == nullptr) {
        return false;
    }
    if (!text.empty()) {
        flanterm_write(detail::console_context, text.data(), text.size());
    }
    return true;
}

bool write(char character) {
    if (detail::console_context == nullptr) {
        return false;
    }
    flanterm_write(detail::console_context, &character, 1);
    return true;
}

bool writeln(std::string_view text) {
    return write(text) && write('\n');
}

bool writeln() {
    return write('\n');
}

bool flush() {
    if (detail::console_context == nullptr) {
        return false;
    }
    flanterm_flush(detail::console_context);
    return true;
}

bool clear() {
    if (detail::console_context == nullptr) {
        return false;
    }
    flanterm_clear(detail::console_context, true);
    return true;
}

bool set_foreground_color(ConsoleColor color, bool bright) {
    if (detail::console_context == nullptr || !valid_color(color)) {
        return false;
    }
    flanterm_set_text_fg(detail::console_context, static_cast<std::size_t>(color), bright);
    return true;
}

bool set_background_color(ConsoleColor color, bool bright) {
    if (detail::console_context == nullptr || !valid_color(color)) {
        return false;
    }
    flanterm_set_text_bg(detail::console_context, static_cast<std::size_t>(color), bright);
    return true;
}

bool reset_text_colors() {
    if (detail::console_context == nullptr) {
        return false;
    }
    flanterm_reset_text_fg(detail::console_context);
    flanterm_reset_text_bg(detail::console_context);
    return true;
}

bool dimensions(std::size_t& columns, std::size_t& rows) {
    if (detail::console_context == nullptr) {
        return false;
    }
    flanterm_get_dimensions(detail::console_context, &columns, &rows);
    return true;
}

} // namespace wnix
