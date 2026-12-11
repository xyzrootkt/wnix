#include <wnix/console.hpp>

#include <cstdarg>
#include <cstddef>

#include <flanterm.h>

namespace {

enum class LengthModifier { none, long_value, long_long_value, size };

constexpr std::size_t max_writef_width = 64;

bool valid_color(wnix::ConsoleColor color) {
    return static_cast<std::uint8_t>(color) <= static_cast<std::uint8_t>(wnix::ConsoleColor::grey);
}

bool write_formatted_text(std::string_view text) {
    std::size_t start = 0;
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (text.data()[index] != '\n') {
            continue;
        }
        if (!wnix::write(std::string_view(text.data() + start, index - start))) {
            return false;
        }
        if ((index == start || text.data()[index - 1] != '\r') && !wnix::write('\r')) {
            return false;
        }
        if (!wnix::write('\n')) {
            return false;
        }
        start = index + 1;
    }
    return wnix::write(std::string_view(text.data() + start, text.size() - start));
}

bool write_padded_text(std::string_view text, std::size_t width) {
    while (text.size() < width) {
        if (!wnix::write(' ')) {
            return false;
        }
        --width;
    }
    return write_formatted_text(text);
}

bool write_number(std::uint64_t value, unsigned base, bool uppercase, bool prefix, bool negative,
                  std::size_t width, char padding) {
    constexpr char lowercase_digits[] = "0123456789abcdef";
    constexpr char uppercase_digits[] = "0123456789ABCDEF";
    const char* digits = uppercase ? uppercase_digits : lowercase_digits;
    char buffer[64];
    std::size_t count = 0;
    do {
        buffer[count++] = digits[value % base];
        value /= base;
    } while (value != 0);

    const std::size_t prefix_size = static_cast<std::size_t>(negative) + (prefix ? 2 : 0);
    const std::size_t padding_count = width > count + prefix_size ? width - count - prefix_size : 0;
    if (padding == ' ') {
        for (std::size_t index = 0; index < padding_count; ++index) {
            if (!wnix::write(' ')) {
                return false;
            }
        }
    }
    if (negative && !wnix::write('-')) {
        return false;
    }
    if (prefix && !wnix::write(uppercase ? "0X" : "0x")) {
        return false;
    }
    if (padding == '0') {
        for (std::size_t index = 0; index < padding_count; ++index) {
            if (!wnix::write('0')) {
                return false;
            }
        }
    }
    while (count > 0) {
        if (!wnix::write(buffer[--count])) {
            return false;
        }
    }
    return true;
}

std::uint64_t signed_magnitude(std::int64_t value) {
    if (value >= 0) {
        return static_cast<std::uint64_t>(value);
    }
    return static_cast<std::uint64_t>(-(value + 1)) + 1;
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

bool write_hex(std::uint64_t value, bool prefix) {
    return write_number(value, 16, false, prefix, false, 0, ' ');
}

bool write_decimal(std::uint64_t value) {
    return write_number(value, 10, false, false, false, 0, ' ');
}

bool writef(const char* format, ...) {
    if (format == nullptr || detail::console_context == nullptr) {
        return false;
    }

    std::va_list arguments;
    va_start(arguments, format);
    bool success = true;
    const char* cursor = format;
    while (*cursor != '\0' && success) {
        if (*cursor != '%') {
            const char* start = cursor;
            while (*cursor != '\0' && *cursor != '%') {
                ++cursor;
            }
            success = write_formatted_text(
                std::string_view(start, static_cast<std::size_t>(cursor - start)));
            continue;
        }

        ++cursor;
        if (*cursor == '%') {
            success = write_formatted_text("%");
            ++cursor;
            continue;
        }

        char padding = ' ';
        if (*cursor == '0') {
            padding = '0';
            ++cursor;
        }

        std::size_t width = 0;
        while (*cursor >= '0' && *cursor <= '9') {
            const auto digit = static_cast<std::size_t>(*cursor - '0');
            if (width > (max_writef_width - digit) / 10) {
                success = false;
                break;
            }
            width = width * 10 + digit;
            ++cursor;
        }
        if (!success) {
            break;
        }

        LengthModifier length = LengthModifier::none;
        if (*cursor == 'l') {
            ++cursor;
            if (*cursor == 'l') {
                length = LengthModifier::long_long_value;
                ++cursor;
            } else {
                length = LengthModifier::long_value;
            }
        } else if (*cursor == 'z') {
            length = LengthModifier::size;
            ++cursor;
        }
        if (*cursor == '\0') {
            success = false;
            break;
        }

        const char conversion = *cursor++;
        switch (conversion) {
        case '%':
            success = length == LengthModifier::none && width == 0 && write_formatted_text("%");
            break;
        case 'c': {
            if (length != LengthModifier::none) {
                success = false;
                break;
            }
            const char character = static_cast<char>(va_arg(arguments, int));
            success = write_padded_text(std::string_view(&character, 1), width);
            break;
        }
        case 's': {
            if (length != LengthModifier::none) {
                success = false;
                break;
            }
            const char* text = va_arg(arguments, const char*);
            success = write_padded_text(text == nullptr ? "(null)" : text, width);
            break;
        }
        case 'd':
        case 'i': {
            std::int64_t value = 0;
            if (length == LengthModifier::long_long_value) {
                value = va_arg(arguments, long long);
            } else if (length == LengthModifier::long_value) {
                value = va_arg(arguments, long);
            } else if (length == LengthModifier::size) {
                value = va_arg(arguments, std::ptrdiff_t);
            } else {
                value = va_arg(arguments, int);
            }
            success =
                write_number(signed_magnitude(value), 10, false, false, value < 0, width, padding);
            break;
        }
        case 'u':
        case 'o':
        case 'x':
        case 'X': {
            std::uint64_t value = 0;
            if (length == LengthModifier::long_long_value) {
                value = va_arg(arguments, unsigned long long);
            } else if (length == LengthModifier::long_value) {
                value = va_arg(arguments, unsigned long);
            } else if (length == LengthModifier::size) {
                value = va_arg(arguments, std::size_t);
            } else {
                value = va_arg(arguments, unsigned int);
            }
            const unsigned base = conversion == 'o' ? 8 : (conversion == 'u' ? 10 : 16);
            success = write_number(value, base, conversion == 'X', false, false, width, padding);
            break;
        }
        case 'p': {
            if (length != LengthModifier::none) {
                success = false;
                break;
            }
            const auto value = reinterpret_cast<std::uintptr_t>(va_arg(arguments, void*));
            success = write_number(value, 16, false, true, false, width, padding);
            break;
        }
        default:
            success = false;
            break;
        }
    }
    va_end(arguments);
    return success;
}

bool writeln(std::string_view text) {
    return write(text) && write('\r') && write('\n');
}

bool writeln() {
    return write('\r') && write('\n');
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
