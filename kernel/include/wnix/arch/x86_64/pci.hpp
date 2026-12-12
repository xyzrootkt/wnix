#pragma once

#include <cstddef>
#include <cstdint>

#include <wnix/arch/x86_64/port_io.hpp>

namespace wnix::arch::x86_64 {

struct PciDevice {
    std::uint8_t bus;
    std::uint8_t device;
    std::uint8_t function;
    std::uint16_t vendor_id;
    std::uint16_t device_id;
    std::uint8_t class_code;
    std::uint8_t subclass;
    std::uint8_t prog_if;
};

/** Reads one 32-bit PCI configuration-space register. */
inline std::uint32_t pci_config_read32(std::uint8_t bus, std::uint8_t device, std::uint8_t function,
                                       std::uint8_t offset) noexcept {
    const std::uint32_t address = 0x80000000U | (static_cast<std::uint32_t>(bus) << 16U) |
                                  (static_cast<std::uint32_t>(device) << 11U) |
                                  (static_cast<std::uint32_t>(function) << 8U) |
                                  (static_cast<std::uint32_t>(offset) & 0xfcU);
    out32(0xcf8, address);
    return in32(0xcfc);
}

inline void pci_config_write32(std::uint8_t bus, std::uint8_t device, std::uint8_t function,
                               std::uint8_t offset, std::uint32_t value) noexcept {
    const std::uint32_t address = 0x80000000U | (static_cast<std::uint32_t>(bus) << 16U) |
                                  (static_cast<std::uint32_t>(device) << 11U) |
                                  (static_cast<std::uint32_t>(function) << 8U) |
                                  (static_cast<std::uint32_t>(offset) & 0xfcU);
    out32(0xcf8, address);
    out32(0xcfc, value);
}

inline std::uint16_t pci_config_read16(std::uint8_t bus, std::uint8_t device, std::uint8_t function,
                                       std::uint8_t offset) noexcept {
    const std::uint32_t value = pci_config_read32(bus, device, function, offset);
    return static_cast<std::uint16_t>((value >> ((offset & 2U) * 8U)) & 0xffffU);
}

inline std::uint8_t pci_config_read8(std::uint8_t bus, std::uint8_t device, std::uint8_t function,
                                     std::uint8_t offset) noexcept {
    const std::uint32_t value = pci_config_read32(bus, device, function, offset);
    return static_cast<std::uint8_t>((value >> ((offset & 3U) * 8U)) & 0xffU);
}

inline std::uint32_t pci_bar(PciDevice device, std::uint8_t bar) noexcept {
    if (bar >= 6) {
        return 0;
    }
    return pci_config_read32(device.bus, device.device, device.function,
                             static_cast<std::uint8_t>(0x10U + bar * 4U));
}

inline std::size_t enumerate_pci(PciDevice* devices, std::size_t capacity) noexcept {
    if (devices == nullptr) {
        return 0;
    }
    std::size_t count = 0;
    for (std::uint16_t bus = 0; bus < 256 && count < capacity; ++bus) {
        for (std::uint16_t device = 0; device < 32 && count < capacity; ++device) {
            for (std::uint16_t function = 0; function < 8 && count < capacity; ++function) {
                const std::uint16_t vendor = pci_config_read16(
                    static_cast<std::uint8_t>(bus), static_cast<std::uint8_t>(device),
                    static_cast<std::uint8_t>(function), 0);
                if (vendor == 0xffffU) {
                    continue;
                }
                const std::uint32_t class_value = pci_config_read32(
                    static_cast<std::uint8_t>(bus), static_cast<std::uint8_t>(device),
                    static_cast<std::uint8_t>(function), 8);
                devices[count++] = {static_cast<std::uint8_t>(bus),
                                    static_cast<std::uint8_t>(device),
                                    static_cast<std::uint8_t>(function),
                                    vendor,
                                    pci_config_read16(static_cast<std::uint8_t>(bus),
                                                      static_cast<std::uint8_t>(device),
                                                      static_cast<std::uint8_t>(function), 2),
                                    static_cast<std::uint8_t>((class_value >> 24U) & 0xffU),
                                    static_cast<std::uint8_t>((class_value >> 16U) & 0xffU),
                                    static_cast<std::uint8_t>((class_value >> 8U) & 0xffU)};
            }
        }
    }
    return count;
}

} // namespace wnix::arch::x86_64
