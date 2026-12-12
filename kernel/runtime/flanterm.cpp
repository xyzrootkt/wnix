#if defined(__x86_64__)
#include <wnix/arch/x86_64/interrupts.hpp>
#include <wnix/arch/x86_64/port_io.hpp>
#include <wnix/arch/x86_64/serial.hpp>
#endif
#include <wnix/console.hpp>

#include <cstdarg>
#include <cstddef>

#include <flanterm.h>

namespace {

enum class LengthModifier { none, long_value, long_long_value, size };

constexpr std::size_t max_writef_width = 64;
#if defined(__x86_64__)
constexpr std::size_t input_line_capacity = 256;
constexpr std::uint8_t keyboard_queue_mask = 0x7f;

volatile char keyboard_queue[keyboard_queue_mask + 1U]{};
volatile std::uint8_t keyboard_queue_head = 0;
volatile std::uint8_t keyboard_queue_tail = 0;
bool left_shift_pressed = false;
bool right_shift_pressed = false;
bool caps_lock_enabled = false;
bool input_initialized = false;
bool serial_skip_line_feed = false;
wnix::arch::x86_64::SerialPort input_serial;
#endif

bool valid_color(wnix::ConsoleColor color) {
    return static_cast<std::uint8_t>(color) <= static_cast<std::uint8_t>(wnix::ConsoleColor::grey);
}

wnix::ConsoleColor nearest_console_color(std::uint8_t red, std::uint8_t green, std::uint8_t blue,
                                         bool& bright) {
    constexpr std::uint8_t normal[8][3] = {{0, 0, 0},     {170, 0, 0},    {0, 170, 0},
                                           {170, 85, 0},  {0, 0, 170},    {170, 0, 170},
                                           {0, 170, 170}, {170, 170, 170}};
    constexpr std::uint8_t bright_palette[8][3] = {{85, 85, 85},   {255, 85, 85},  {85, 255, 85},
                                                   {255, 255, 85}, {85, 85, 255},  {255, 85, 255},
                                                   {85, 255, 255}, {255, 255, 255}};

    std::uint64_t nearest_distance = UINT64_MAX;
    wnix::ConsoleColor nearest = wnix::ConsoleColor::black;
    bright = false;
    for (std::size_t index = 0; index < 8; ++index) {
        const auto normal_distance =
            static_cast<std::uint64_t>((red - normal[index][0]) * (red - normal[index][0])) +
            static_cast<std::uint64_t>((green - normal[index][1]) * (green - normal[index][1])) +
            static_cast<std::uint64_t>((blue - normal[index][2]) * (blue - normal[index][2]));
        if (normal_distance < nearest_distance) {
            nearest_distance = normal_distance;
            nearest = static_cast<wnix::ConsoleColor>(index);
            bright = false;
        }
        const auto bright_distance =
            static_cast<std::uint64_t>((red - bright_palette[index][0]) *
                                       (red - bright_palette[index][0])) +
            static_cast<std::uint64_t>((green - bright_palette[index][1]) *
                                       (green - bright_palette[index][1])) +
            static_cast<std::uint64_t>((blue - bright_palette[index][2]) *
                                       (blue - bright_palette[index][2]));
        if (bright_distance < nearest_distance) {
            nearest_distance = bright_distance;
            nearest = static_cast<wnix::ConsoleColor>(index);
            bright = true;
        }
    }
    return nearest;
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

#if defined(__x86_64__)
bool interrupts_were_enabled() noexcept {
    std::uint64_t flags;
    asm volatile("pushfq; popq %0" : "=r"(flags) : : "memory");
    return (flags & (1U << 9U)) != 0;
}

void enqueue_keyboard_character(char character) noexcept {
    const auto next = static_cast<std::uint8_t>((keyboard_queue_head + 1U) & keyboard_queue_mask);
    if (next != keyboard_queue_tail) {
        keyboard_queue[keyboard_queue_head] = character;
        keyboard_queue_head = next;
    }
}

bool dequeue_keyboard_character(char& character) noexcept {
    const bool was_enabled = interrupts_were_enabled();
    wnix::arch::x86_64::disable_interrupts();
    if (keyboard_queue_tail == keyboard_queue_head) {
        if (was_enabled) {
            wnix::arch::x86_64::enable_interrupts();
        }
        return false;
    }
    character = keyboard_queue[keyboard_queue_tail];
    keyboard_queue_tail =
        static_cast<std::uint8_t>((keyboard_queue_tail + 1U) & keyboard_queue_mask);
    if (was_enabled) {
        wnix::arch::x86_64::enable_interrupts();
    }
    return true;
}

char translate_scancode(std::uint8_t scancode) noexcept {
    char normal = '\0';
    char shifted = '\0';
    switch (scancode) {
    case 0x02:
        normal = '1';
        shifted = '!';
        break;
    case 0x03:
        normal = '2';
        shifted = '@';
        break;
    case 0x04:
        normal = '3';
        shifted = '#';
        break;
    case 0x05:
        normal = '4';
        shifted = '$';
        break;
    case 0x06:
        normal = '5';
        shifted = '%';
        break;
    case 0x07:
        normal = '6';
        shifted = '^';
        break;
    case 0x08:
        normal = '7';
        shifted = '&';
        break;
    case 0x09:
        normal = '8';
        shifted = '*';
        break;
    case 0x0a:
        normal = '9';
        shifted = '(';
        break;
    case 0x0b:
        normal = '0';
        shifted = ')';
        break;
    case 0x0c:
        normal = '-';
        shifted = '_';
        break;
    case 0x0d:
        normal = '=';
        shifted = '+';
        break;
    case 0x10:
        normal = 'q';
        break;
    case 0x11:
        normal = 'w';
        break;
    case 0x12:
        normal = 'e';
        break;
    case 0x13:
        normal = 'r';
        break;
    case 0x14:
        normal = 't';
        break;
    case 0x15:
        normal = 'y';
        break;
    case 0x16:
        normal = 'u';
        break;
    case 0x17:
        normal = 'i';
        break;
    case 0x18:
        normal = 'o';
        break;
    case 0x19:
        normal = 'p';
        break;
    case 0x1a:
        normal = '[';
        shifted = '{';
        break;
    case 0x1b:
        normal = ']';
        shifted = '}';
        break;
    case 0x1c:
        return '\n';
    case 0x1e:
        normal = 'a';
        break;
    case 0x1f:
        normal = 's';
        break;
    case 0x20:
        normal = 'd';
        break;
    case 0x21:
        normal = 'f';
        break;
    case 0x22:
        normal = 'g';
        break;
    case 0x23:
        normal = 'h';
        break;
    case 0x24:
        normal = 'j';
        break;
    case 0x25:
        normal = 'k';
        break;
    case 0x26:
        normal = 'l';
        break;
    case 0x27:
        normal = ';';
        shifted = ':';
        break;
    case 0x28:
        normal = '\'';
        shifted = '"';
        break;
    case 0x29:
        normal = '`';
        shifted = '~';
        break;
    case 0x2b:
        normal = '\\';
        shifted = '|';
        break;
    case 0x2c:
        normal = 'z';
        break;
    case 0x2d:
        normal = 'x';
        break;
    case 0x2e:
        normal = 'c';
        break;
    case 0x2f:
        normal = 'v';
        break;
    case 0x30:
        normal = 'b';
        break;
    case 0x31:
        normal = 'n';
        break;
    case 0x32:
        normal = 'm';
        break;
    case 0x33:
        normal = ',';
        shifted = '<';
        break;
    case 0x34:
        normal = '.';
        shifted = '>';
        break;
    case 0x35:
        normal = '/';
        shifted = '?';
        break;
    case 0x39:
        return ' ';
    case 0x0e:
        return '\b';
    case 0x0f:
        return '\t';
    default:
        return '\0';
    }

    if (normal >= 'a' && normal <= 'z') {
        const bool uppercase = (left_shift_pressed || right_shift_pressed) != caps_lock_enabled;
        return uppercase ? static_cast<char>(normal - 'a' + 'A') : normal;
    }
    return (left_shift_pressed || right_shift_pressed) && shifted != '\0' ? shifted : normal;
}

void keyboard_input_irq_handler(wnix::arch::x86_64::InterruptFrame&) noexcept {
    const auto scancode = wnix::arch::x86_64::in8(0x60);
    if (scancode == 0x2a) {
        left_shift_pressed = true;
        return;
    }
    if (scancode == 0xaa) {
        left_shift_pressed = false;
        return;
    }
    if (scancode == 0x36) {
        right_shift_pressed = true;
        return;
    }
    if (scancode == 0xb6) {
        right_shift_pressed = false;
        return;
    }
    if (scancode == 0x3a) {
        caps_lock_enabled = !caps_lock_enabled;
        return;
    }
    if ((scancode & 0x80U) != 0) {
        return;
    }

    const char character = translate_scancode(scancode);
    if (character != '\0') {
        enqueue_keyboard_character(character);
    }
}

bool is_space(char character) noexcept {
    return character == ' ' || character == '\t' || character == '\n' || character == '\r' ||
           character == '\f' || character == '\v';
}

void skip_spaces(const char*& input) noexcept {
    while (is_space(*input)) {
        ++input;
    }
}

int digit_value(char character) noexcept {
    if (character >= '0' && character <= '9') {
        return character - '0';
    }
    if (character >= 'a' && character <= 'f') {
        return character - 'a' + 10;
    }
    if (character >= 'A' && character <= 'F') {
        return character - 'A' + 10;
    }
    return -1;
}

bool parse_integer(const char*& input, std::size_t width, int requested_base, bool signed_value,
                   long long& signed_result, unsigned long long& unsigned_result) noexcept {
    const char* cursor = input;
    std::size_t consumed = 0;
    bool negative = false;
    if (consumed < width && (*cursor == '-' || *cursor == '+')) {
        negative = *cursor == '-';
        ++cursor;
        ++consumed;
    }

    int base = requested_base;
    if (base == 0) {
        if (consumed + 1 < width && cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X')) {
            base = 16;
            cursor += 2;
            consumed += 2;
        } else {
            base = cursor[0] == '0' ? 8 : 10;
        }
    } else if (base == 16 && consumed + 1 < width && cursor[0] == '0' &&
               (cursor[1] == 'x' || cursor[1] == 'X')) {
        cursor += 2;
        consumed += 2;
    }

    const char* digits_begin = cursor;
    unsigned long long magnitude = 0;
    while (consumed < width && *cursor != '\0') {
        const int digit = digit_value(*cursor);
        if (digit < 0 || digit >= base) {
            break;
        }
        const auto unsigned_digit = static_cast<unsigned long long>(digit);
        if (magnitude > (UINT64_MAX - unsigned_digit) / static_cast<unsigned long long>(base)) {
            return false;
        }
        magnitude = magnitude * static_cast<unsigned long long>(base) + unsigned_digit;
        ++cursor;
        ++consumed;
    }
    if (cursor == digits_begin) {
        return false;
    }

    if (signed_value) {
        constexpr unsigned long long signed_max = 0x7fffffffffffffffULL;
        if ((!negative && magnitude > signed_max) || (negative && magnitude > signed_max + 1ULL)) {
            return false;
        }
        if (negative && magnitude == signed_max + 1ULL) {
            signed_result = -static_cast<long long>(signed_max) - 1LL;
        } else {
            signed_result = static_cast<long long>(magnitude);
            if (negative) {
                signed_result = -signed_result;
            }
        }
    } else {
        unsigned_result = negative ? 0ULL - magnitude : magnitude;
    }
    input = cursor;
    return true;
}

enum class ScanLength { none, hh, h, l, ll, z };

bool read_input_line(wnix::InputSource source, char (&line)[input_line_capacity]) noexcept {
    std::size_t length = 0;
    for (;;) {
        char character = '\0';
        if (source == wnix::InputSource::keyboard) {
            while (!dequeue_keyboard_character(character)) {
                asm volatile("sti; hlt" : : : "memory");
            }
        } else {
            while (!input_serial.read(character)) {
                asm volatile("pause");
            }
        }

        if (source == wnix::InputSource::serial && serial_skip_line_feed) {
            serial_skip_line_feed = false;
            if (character == '\n') {
                continue;
            }
        }
        if (character == '\r' || character == '\n') {
            if (source == wnix::InputSource::serial && character == '\r') {
                serial_skip_line_feed = true;
            }
            line[length] = '\0';
            wnix::write("\r\n");
            return true;
        }
        if (character == '\b' || character == 0x7f) {
            if (length > 0) {
                --length;
                wnix::write("\b \b");
            }
            continue;
        }
        if (static_cast<unsigned char>(character) < 0x20U ||
            static_cast<unsigned char>(character) > 0x7eU) {
            continue;
        }
        if (length + 1 < input_line_capacity) {
            line[length++] = character;
            wnix::write(character);
        }
    }
}

int parse_scan_line(const char* format, const char* input, va_list arguments) noexcept {
    if (format == nullptr) {
        return -1;
    }
    const char* const input_start = input;
    int assignments = 0;

    while (*format != '\0') {
        if (is_space(*format)) {
            while (is_space(*format)) {
                ++format;
            }
            skip_spaces(input);
            continue;
        }
        if (*format != '%') {
            if (*input != *format) {
                return assignments;
            }
            ++format;
            ++input;
            continue;
        }

        ++format;
        if (*format == '%') {
            if (*input != '%') {
                return assignments;
            }
            ++format;
            ++input;
            continue;
        }

        bool suppress_assignment = false;
        if (*format == '*') {
            suppress_assignment = true;
            ++format;
        }

        std::size_t width = input_line_capacity - 1;
        bool explicit_width = false;
        if (*format >= '0' && *format <= '9') {
            explicit_width = true;
            width = 0;
            while (*format >= '0' && *format <= '9') {
                const std::size_t digit = static_cast<std::size_t>(*format - '0');
                if (width > (input_line_capacity - 1 - digit) / 10) {
                    return assignments;
                }
                width = width * 10 + digit;
                ++format;
            }
            if (width == 0) {
                return assignments;
            }
        }

        ScanLength length = ScanLength::none;
        if (*format == 'h') {
            ++format;
            if (*format == 'h') {
                ++format;
                length = ScanLength::hh;
            } else {
                length = ScanLength::h;
            }
        } else if (*format == 'l') {
            ++format;
            if (*format == 'l') {
                ++format;
                length = ScanLength::ll;
            } else {
                length = ScanLength::l;
            }
        } else if (*format == 'z') {
            ++format;
            length = ScanLength::z;
        }

        const char conversion = *format++;
        if (conversion == 'c') {
            const std::size_t character_count = explicit_width ? width : 1;
            for (std::size_t i = 0; i < character_count; ++i) {
                if (input[i] == '\0') {
                    return assignments;
                }
            }
            if (!suppress_assignment) {
                char* destination = va_arg(arguments, char*);
                for (std::size_t i = 0; i < character_count; ++i) {
                    destination[i] = input[i];
                }
                ++assignments;
            }
            input += character_count;
            continue;
        }

        if (conversion == 's') {
            if (length != ScanLength::none || !explicit_width) {
                return assignments;
            }
            skip_spaces(input);
            std::size_t token_length = 0;
            while (input[token_length] != '\0' && !is_space(input[token_length]) &&
                   token_length < width) {
                ++token_length;
            }
            if (token_length == 0) {
                return assignments;
            }
            if (!suppress_assignment) {
                char* destination = va_arg(arguments, char*);
                for (std::size_t i = 0; i < token_length; ++i) {
                    destination[i] = input[i];
                }
                destination[token_length] = '\0';
                ++assignments;
            }
            input += token_length;
            continue;
        }

        if (conversion == 'n') {
            if (!suppress_assignment) {
                const auto consumed = static_cast<int>(input - input_start);
                switch (length) {
                case ScanLength::hh:
                    *va_arg(arguments, signed char*) = static_cast<signed char>(consumed);
                    break;
                case ScanLength::h:
                    *va_arg(arguments, short*) = static_cast<short>(consumed);
                    break;
                case ScanLength::l:
                    *va_arg(arguments, long*) = static_cast<long>(consumed);
                    break;
                case ScanLength::ll:
                    *va_arg(arguments, long long*) = static_cast<long long>(consumed);
                    break;
                case ScanLength::z:
                    *va_arg(arguments, std::ptrdiff_t*) = static_cast<std::ptrdiff_t>(consumed);
                    break;
                case ScanLength::none:
                    *va_arg(arguments, int*) = consumed;
                    break;
                }
            }
            continue;
        }

        const bool signed_conversion = conversion == 'd' || conversion == 'i';
        const bool pointer_conversion = conversion == 'p';
        int base = 10;
        if (conversion == 'i') {
            base = 0;
        } else if (conversion == 'o') {
            base = 8;
        } else if (conversion == 'x' || conversion == 'X' || pointer_conversion) {
            base = 16;
        } else if (conversion != 'd' && conversion != 'u') {
            return assignments;
        }

        skip_spaces(input);
        long long signed_result = 0;
        unsigned long long unsigned_result = 0;
        if (!parse_integer(input, width, base, signed_conversion, signed_result, unsigned_result)) {
            return assignments;
        }
        if (suppress_assignment) {
            continue;
        }
        if (pointer_conversion) {
            *va_arg(arguments, void**) =
                reinterpret_cast<void*>(static_cast<std::uintptr_t>(unsigned_result));
            ++assignments;
            continue;
        }
        if (signed_conversion) {
            switch (length) {
            case ScanLength::hh:
                *va_arg(arguments, signed char*) = static_cast<signed char>(signed_result);
                break;
            case ScanLength::h:
                *va_arg(arguments, short*) = static_cast<short>(signed_result);
                break;
            case ScanLength::l:
                *va_arg(arguments, long*) = static_cast<long>(signed_result);
                break;
            case ScanLength::ll:
                *va_arg(arguments, long long*) = signed_result;
                break;
            case ScanLength::z:
                *va_arg(arguments, std::ptrdiff_t*) = static_cast<std::ptrdiff_t>(signed_result);
                break;
            case ScanLength::none:
                *va_arg(arguments, int*) = static_cast<int>(signed_result);
                break;
            }
        } else {
            switch (length) {
            case ScanLength::hh:
                *va_arg(arguments, unsigned char*) = static_cast<unsigned char>(unsigned_result);
                break;
            case ScanLength::h:
                *va_arg(arguments, unsigned short*) = static_cast<unsigned short>(unsigned_result);
                break;
            case ScanLength::l:
                *va_arg(arguments, unsigned long*) = static_cast<unsigned long>(unsigned_result);
                break;
            case ScanLength::ll:
                *va_arg(arguments, unsigned long long*) = unsigned_result;
                break;
            case ScanLength::z:
                *va_arg(arguments, std::size_t*) = static_cast<std::size_t>(unsigned_result);
                break;
            case ScanLength::none:
                *va_arg(arguments, unsigned int*) = static_cast<unsigned int>(unsigned_result);
                break;
            }
        }
        ++assignments;
    }
    return assignments;
}

int scan_input(wnix::InputSource source, const char* format, va_list arguments) noexcept {
    if (!input_initialized || format == nullptr ||
        (source != wnix::InputSource::keyboard && source != wnix::InputSource::serial)) {
        return -1;
    }
    if (source == wnix::InputSource::keyboard && !interrupts_were_enabled()) {
        return -1;
    }

    char line[input_line_capacity];
    if (!read_input_line(source, line)) {
        return -1;
    }
    return parse_scan_line(format, line, arguments);
}
#endif

} // namespace

#if defined(__x86_64__)
namespace wnix::detail {

int scan_buffer(const char* input, const char* format, ...) {
    std::va_list arguments;
    va_start(arguments, format);
    const int result = parse_scan_line(format, input, arguments);
    va_end(arguments);
    return result;
}

} // namespace wnix::detail
#endif

namespace wnix::detail {

extern flanterm_context* console_context;
using FramebufferInfo = wnix::FramebufferInfo;
extern FramebufferInfo framebuffer_info_value;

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

bool set_foreground_rgb(std::uint8_t red, std::uint8_t green, std::uint8_t blue) {
    bool bright = false;
    const ConsoleColor color = nearest_console_color(red, green, blue, bright);
    return set_foreground_color(color, bright);
}

bool set_background_rgb(std::uint8_t red, std::uint8_t green, std::uint8_t blue) {
    bool bright = false;
    const ConsoleColor color = nearest_console_color(red, green, blue, bright);
    return set_background_color(color, bright);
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

bool framebuffer_info(FramebufferInfo& info) noexcept {
    if (detail::framebuffer_info_value.address == nullptr) {
        return false;
    }
    info = detail::framebuffer_info_value;
    return true;
}

std::uint32_t pack_rgb(std::uint8_t red, std::uint8_t green, std::uint8_t blue) noexcept {
    const FramebufferInfo& info = detail::framebuffer_info_value;
    const std::uint32_t red_value =
        (static_cast<std::uint32_t>(red) * ((1U << info.red_mask_size) - 1U)) / 255U;
    const std::uint32_t green_value =
        (static_cast<std::uint32_t>(green) * ((1U << info.green_mask_size) - 1U)) / 255U;
    const std::uint32_t blue_value =
        (static_cast<std::uint32_t>(blue) * ((1U << info.blue_mask_size) - 1U)) / 255U;
    return (red_value << info.red_mask_shift) | (green_value << info.green_mask_shift) |
           (blue_value << info.blue_mask_shift);
}

bool set_pixel(std::size_t x, std::size_t y, std::uint8_t red, std::uint8_t green,
               std::uint8_t blue) noexcept {
    const FramebufferInfo& info = detail::framebuffer_info_value;
    if (info.address == nullptr || info.bpp != 32 || x >= info.width || y >= info.height) {
        return false;
    }
    auto* row = reinterpret_cast<std::uint8_t*>(info.address) + y * info.pitch;
    reinterpret_cast<std::uint32_t*>(row)[x] = pack_rgb(red, green, blue);
    return true;
}

bool fill_rect(std::size_t x, std::size_t y, std::size_t width, std::size_t height,
               std::uint8_t red, std::uint8_t green, std::uint8_t blue) noexcept {
    if (width == 0 || height == 0) {
        return true;
    }
    const FramebufferInfo& info = detail::framebuffer_info_value;
    if (info.address == nullptr || x >= info.width || y >= info.height) {
        return false;
    }
    const std::size_t right = x + width < info.width ? x + width : info.width;
    const std::size_t bottom = y + height < info.height ? y + height : info.height;
    for (std::size_t row = y; row < bottom; ++row) {
        for (std::size_t column = x; column < right; ++column) {
            if (!set_pixel(column, row, red, green, blue)) {
                return false;
            }
        }
    }
    return true;
}

bool clear_framebuffer(std::uint8_t red, std::uint8_t green, std::uint8_t blue) noexcept {
    const FramebufferInfo& info = detail::framebuffer_info_value;
    if (info.address == nullptr) {
        return false;
    }
    return fill_rect(0, 0, info.width, info.height, red, green, blue);
}

bool initialize_input() noexcept {
#if defined(__x86_64__)
    if (input_initialized) {
        return true;
    }

    keyboard_queue_head = 0;
    keyboard_queue_tail = 0;
    left_shift_pressed = false;
    right_shift_pressed = false;
    caps_lock_enabled = false;
    serial_skip_line_feed = false;
    input_serial.initialize();

    if (!arch::x86_64::set_irq_handler(1, keyboard_input_irq_handler) ||
        !arch::x86_64::enable_irq(1)) {
        return false;
    }
    input_initialized = true;
    return true;
#else
    return false;
#endif
}

int scanf(const char* format, ...) {
#if defined(__x86_64__)
    std::va_list arguments;
    va_start(arguments, format);
    const int result = scan_input(stdin, format, arguments);
    va_end(arguments);
    return result;
#else
    (void)format;
    return -1;
#endif
}

int scanf(InputSource source, const char* format, ...) {
#if defined(__x86_64__)
    std::va_list arguments;
    va_start(arguments, format);
    const int result = scan_input(source, format, arguments);
    va_end(arguments);
    return result;
#else
    (void)source;
    (void)format;
    return -1;
#endif
}

} // namespace wnix
