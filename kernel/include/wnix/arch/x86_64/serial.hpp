#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include <wnix/arch/x86_64/port_io.hpp>

namespace wnix::arch::x86_64 {

class SerialPort {
  public:
    /** Default COM1 base port. */
    static constexpr std::uint16_t com1 = 0x3f8;

    explicit constexpr SerialPort(std::uint16_t base = com1) noexcept : base_(base) {}

    void initialize() noexcept {
        out8(static_cast<std::uint16_t>(base_ + 1U), 0x00);
        out8(static_cast<std::uint16_t>(base_ + 3U), 0x80);
        out8(base_, 0x03);
        out8(static_cast<std::uint16_t>(base_ + 1U), 0x00);
        out8(static_cast<std::uint16_t>(base_ + 3U), 0x03);
        out8(static_cast<std::uint16_t>(base_ + 2U), 0xc7);
        out8(static_cast<std::uint16_t>(base_ + 4U), 0x0b);
        initialized_ = true;
    }

    bool initialized() const noexcept {
        return initialized_;
    }

    bool write(char character) noexcept {
        if (!initialized_) {
            return false;
        }

        for (std::size_t attempt = 0; attempt < transmit_timeout; ++attempt) {
            if ((in8(static_cast<std::uint16_t>(base_ + 5U)) & 0x20U) != 0) {
                out8(base_, static_cast<std::uint8_t>(character));
                return true;
            }
        }
        return false;
    }

    bool write(std::string_view text) noexcept {
        for (const char character : text) {
            if (!write(character)) {
                return false;
            }
        }
        return true;
    }

    bool read(char& character) noexcept {
        if (!initialized_ || (in8(static_cast<std::uint16_t>(base_ + 5U)) & 0x01U) == 0) {
            return false;
        }
        character = static_cast<char>(in8(base_));
        return true;
    }

    bool writeln(std::string_view text) noexcept {
        return write(text) && write("\r\n");
    }

    bool writeln() noexcept {
        return write("\r\n");
    }

    bool write_hex(std::uint64_t value, bool prefix = true) noexcept {
        constexpr char digits[] = "0123456789abcdef";
        char buffer[16];
        std::size_t length = 0;
        do {
            buffer[length++] = digits[value & 0xfU];
            value >>= 4U;
        } while (value != 0);

        if (prefix && !write("0x")) {
            return false;
        }
        while (length > 0) {
            if (!write(buffer[--length])) {
                return false;
            }
        }
        return true;
    }

    bool write_decimal(std::uint64_t value) noexcept {
        char buffer[20];
        std::size_t length = 0;
        do {
            buffer[length++] = static_cast<char>('0' + value % 10U);
            value /= 10U;
        } while (value != 0);

        while (length > 0) {
            if (!write(buffer[--length])) {
                return false;
            }
        }
        return true;
    }

  private:
    static constexpr std::size_t transmit_timeout = 100000;

    std::uint16_t base_;
    bool initialized_ = false;
};

} // namespace wnix::arch::x86_64
