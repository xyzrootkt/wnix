#pragma once

#include <cstddef>
#include <cstdint>

#include <wnix/acpi/acpi.hpp>
#include <wnix/arch/x86_64/port_io.hpp>

namespace wnix::arch::x86_64 {

class PitTimer {
  public:
    static constexpr std::uint32_t base_frequency = 1193182;

    /** Configures PIT channel 0 for the requested frequency. */
    bool initialize(std::uint32_t frequency = 1000) noexcept {
        if (frequency == 0 || frequency > base_frequency) {
            return false;
        }
        std::uint32_t divisor = base_frequency / frequency;
        if (divisor == 0 || divisor > 0xffffU) {
            return false;
        }
        if (base_frequency / divisor != frequency) {
            divisor = static_cast<std::uint32_t>((base_frequency + frequency / 2U) / frequency);
        }
        out8(0x43, 0x36);
        out8(0x40, static_cast<std::uint8_t>(divisor));
        out8(0x40, static_cast<std::uint8_t>(divisor >> 8U));
        divisor_ = divisor;
        return true;
    }

    std::uint16_t remaining() const noexcept {
        out8(0x43, 0x00);
        const std::uint16_t low = in8(0x40);
        const std::uint16_t high = in8(0x40);
        return static_cast<std::uint16_t>(low | (high << 8U));
    }

    void sleep(std::uint64_t milliseconds) const noexcept {
        if (divisor_ == 0) {
            return;
        }
        const std::uint64_t desired_ticks = milliseconds * base_frequency / (divisor_ * 1000U);
        std::uint64_t elapsed = 0;
        std::uint16_t previous = remaining();
        while (elapsed < desired_ticks) {
            const std::uint16_t current = remaining();
            if (current <= previous) {
                elapsed += previous - current;
            } else {
                elapsed += divisor_ - (current - previous);
            }
            previous = current;
            asm volatile("pause");
        }
    }

  private:
    std::uint32_t divisor_ = 0;
};

class HpetTimer {
  public:
    /** Initializes an HPET at the physical base found in the ACPI HPET table. */
    bool initialize(const wnix::acpi::Hpet* hpet) noexcept {
        if (hpet == nullptr || hpet->base_address.address_space != 0 ||
            hpet->base_address.address == 0) {
            return false;
        }
        base_address_ = hpet->base_address.address;
        const std::uint64_t capabilities = read64(0);
        period_femtoseconds_ = static_cast<std::uint32_t>(capabilities >> 32U);
        if (period_femtoseconds_ == 0) {
            return false;
        }
        write64(0x10, read64(0x10) | 1U);
        return true;
    }

    std::uint64_t ticks() const noexcept {
        return base_address_ == 0 ? 0 : read64(0xf0);
    }

    std::uint64_t milliseconds() const noexcept {
        if (period_femtoseconds_ == 0) {
            return 0;
        }
        return ticks() * static_cast<std::uint64_t>(period_femtoseconds_) / 1000000000000ULL;
    }

    void sleep(std::uint64_t duration_milliseconds) const noexcept {
        if (base_address_ == 0 || period_femtoseconds_ == 0) {
            return;
        }
        const std::uint64_t start = milliseconds();
        while (milliseconds() - start < duration_milliseconds) {
            asm volatile("pause");
        }
    }

  private:
    std::uintptr_t base_address_ = 0;
    std::uint32_t period_femtoseconds_ = 0;

    std::uint64_t read64(std::size_t offset) const noexcept {
        return *reinterpret_cast<const volatile std::uint64_t*>(base_address_ + offset);
    }

    void write64(std::size_t offset, std::uint64_t value) const noexcept {
        *reinterpret_cast<volatile std::uint64_t*>(base_address_ + offset) = value;
    }
};

} // namespace wnix::arch::x86_64
