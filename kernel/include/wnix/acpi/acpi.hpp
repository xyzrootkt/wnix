#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace wnix::acpi {

struct __attribute__((packed)) DescriptionHeader {
    char signature[4];
    std::uint32_t length;
    std::uint8_t revision;
    std::uint8_t checksum;
    char oem_id[6];
    char oem_table_id[8];
    std::uint32_t oem_revision;
    std::uint32_t creator_id;
    std::uint32_t creator_revision;
};

struct __attribute__((packed)) Rsdp {
    char signature[8];
    std::uint8_t checksum;
    char oem_id[6];
    std::uint8_t revision;
    std::uint32_t rsdt_address;
};

struct __attribute__((packed)) Xsdp : Rsdp {
    std::uint32_t length;
    std::uint64_t xsdt_address;
    std::uint8_t extended_checksum;
    std::uint8_t reserved[3];
};

struct __attribute__((packed)) GenericAddress {
    std::uint8_t address_space;
    std::uint8_t bit_width;
    std::uint8_t bit_offset;
    std::uint8_t access_size;
    std::uint64_t address;
};

struct __attribute__((packed)) Madt {
    DescriptionHeader header;
    std::uint32_t local_apic_address;
    std::uint32_t flags;
};

struct __attribute__((packed)) MadtEntry {
    std::uint8_t type;
    std::uint8_t length;
};

struct __attribute__((packed)) MadtLocalApic {
    std::uint8_t type;
    std::uint8_t length;
    std::uint8_t acpi_processor_id;
    std::uint8_t apic_id;
    std::uint32_t flags;
};

struct __attribute__((packed)) MadtIoApic {
    std::uint8_t type;
    std::uint8_t length;
    std::uint8_t io_apic_id;
    std::uint8_t reserved;
    std::uint32_t address;
    std::uint32_t global_system_interrupt_base;
};

struct __attribute__((packed)) MadtInterruptSourceOverride {
    std::uint8_t type;
    std::uint8_t length;
    std::uint8_t bus;
    std::uint8_t source;
    std::uint32_t global_system_interrupt;
    std::uint16_t flags;
};

struct __attribute__((packed)) MadtLocalApicAddressOverride {
    std::uint8_t type;
    std::uint8_t length;
    std::uint16_t reserved;
    std::uint64_t address;
};

struct __attribute__((packed)) Hpet {
    DescriptionHeader header;
    std::uint32_t event_timer_block_id;
    GenericAddress base_address;
    std::uint8_t hpet_number;
    std::uint16_t minimum_clock_tick;
    std::uint8_t page_protection;
};

class AcpiContext {
  public:
    /**
     * Validates an RSDP and resolves its RSDT or XSDT table directory.
     * The supplied address must be accessible by the kernel.
     */
    bool initialize(std::uintptr_t rsdp_address) noexcept {
        if (rsdp_address == 0) {
            return false;
        }
        const auto& rsdp = *reinterpret_cast<const Rsdp*>(rsdp_address);
        if (!valid_signature(rsdp.signature, "RSD PTR ", 8) ||
            !checksum(reinterpret_cast<const std::uint8_t*>(&rsdp), rsdp.revision >= 2 ? 36 : 20)) {
            return false;
        }
        if (rsdp.revision >= 2) {
            const auto& xsdp = *reinterpret_cast<const Xsdp*>(rsdp_address);
            table_directory_ = static_cast<std::uintptr_t>(xsdp.xsdt_address);
            table_directory_extended_ = true;
        } else {
            table_directory_ = rsdp.rsdt_address;
            table_directory_extended_ = false;
        }
        if (table_directory_ == 0) {
            return false;
        }
        const auto& directory = *reinterpret_cast<const DescriptionHeader*>(table_directory_);
        table_directory_length_ = directory.length;
        return table_directory_length_ >= sizeof(DescriptionHeader);
    }

    const DescriptionHeader* find_table(const char (&signature)[5]) const noexcept {
        if (table_directory_ == 0 || table_directory_length_ < sizeof(DescriptionHeader)) {
            return nullptr;
        }

        const std::size_t entry_size = table_directory_extended_ ? 8 : 4;
        const std::size_t entry_offset = sizeof(DescriptionHeader);
        const std::size_t entry_count = (table_directory_length_ - entry_offset) / entry_size;
        for (std::size_t index = 0; index < entry_count; ++index) {
            std::uintptr_t table_address = 0;
            if (table_directory_extended_) {
                table_address = static_cast<std::uintptr_t>(*reinterpret_cast<const std::uint64_t*>(
                    table_directory_ + entry_offset + index * entry_size));
            } else {
                table_address = *reinterpret_cast<const std::uint32_t*>(
                    table_directory_ + entry_offset + index * entry_size);
            }
            if (table_address == 0) {
                continue;
            }
            const auto* header = reinterpret_cast<const DescriptionHeader*>(table_address);
            if (header->length >= sizeof(DescriptionHeader) &&
                valid_signature(header->signature, signature, 4) &&
                checksum(reinterpret_cast<const std::uint8_t*>(header), header->length)) {
                return header;
            }
        }
        return nullptr;
    }

    const Madt* madt() const noexcept {
        return reinterpret_cast<const Madt*>(find_table("APIC"));
    }

    const Hpet* hpet() const noexcept {
        return reinterpret_cast<const Hpet*>(find_table("HPET"));
    }

  private:
    std::uintptr_t table_directory_ = 0;
    std::size_t table_directory_length_ = 0;
    bool table_directory_extended_ = false;

    static bool valid_signature(const char* actual, const char* expected,
                                std::size_t length) noexcept {
        for (std::size_t index = 0; index < length; ++index) {
            if (actual[index] != expected[index]) {
                return false;
            }
        }
        return true;
    }

    static bool checksum(const std::uint8_t* data, std::size_t length) noexcept {
        std::uint8_t total = 0;
        for (std::size_t index = 0; index < length; ++index) {
            total = static_cast<std::uint8_t>(total + data[index]);
        }
        return total == 0;
    }
};

struct MadtInfo {
    std::uint32_t local_apic_address = 0;
    std::uint32_t flags = 0;
    std::uint64_t local_apic_address_override = 0;
    std::size_t processor_count = 0;
    std::uint8_t processor_apic_ids[64]{};
    std::size_t io_apic_count = 0;
    std::uint32_t io_apic_addresses[64]{};
    std::uint32_t io_apic_interrupt_bases[64]{};
    std::size_t override_count = 0;
    std::uint8_t override_sources[64]{};
    std::uint32_t override_interrupts[64]{};
};

/** Parses processor, I/O APIC, override, and address-override entries from MADT/APIC. */
inline bool enumerate_madt(const Madt* madt, MadtInfo& info) noexcept {
    if (madt == nullptr || madt->header.length < sizeof(Madt)) {
        return false;
    }
    info = MadtInfo();
    info.local_apic_address = madt->local_apic_address;
    info.flags = madt->flags;

    std::size_t offset = sizeof(Madt);
    while (offset + sizeof(MadtEntry) <= madt->header.length) {
        const auto* entry = reinterpret_cast<const MadtEntry*>(
            reinterpret_cast<const std::uint8_t*>(madt) + offset);
        if (entry->length < sizeof(MadtEntry) || offset + entry->length > madt->header.length) {
            return false;
        }
        if (entry->type == 0 && entry->length >= sizeof(MadtLocalApic) &&
            info.processor_count < 64) {
            const auto* processor = reinterpret_cast<const MadtLocalApic*>(
                reinterpret_cast<const std::uint8_t*>(madt) + offset);
            if ((processor->flags & 1U) != 0) {
                info.processor_apic_ids[info.processor_count++] = processor->apic_id;
            }
        } else if (entry->type == 1 && entry->length >= sizeof(MadtIoApic) &&
                   info.io_apic_count < 64) {
            const auto* io_apic = reinterpret_cast<const MadtIoApic*>(
                reinterpret_cast<const std::uint8_t*>(madt) + offset);
            info.io_apic_addresses[info.io_apic_count] = io_apic->address;
            info.io_apic_interrupt_bases[info.io_apic_count] =
                io_apic->global_system_interrupt_base;
            ++info.io_apic_count;
        } else if (entry->type == 2 && entry->length >= sizeof(MadtInterruptSourceOverride) &&
                   info.override_count < 64) {
            const auto* interrupt_override = reinterpret_cast<const MadtInterruptSourceOverride*>(
                reinterpret_cast<const std::uint8_t*>(madt) + offset);
            info.override_sources[info.override_count] = interrupt_override->source;
            info.override_interrupts[info.override_count] =
                interrupt_override->global_system_interrupt;
            ++info.override_count;
        } else if (entry->type == 5 && entry->length >= sizeof(MadtLocalApicAddressOverride)) {
            const auto* address_override = reinterpret_cast<const MadtLocalApicAddressOverride*>(
                reinterpret_cast<const std::uint8_t*>(madt) + offset);
            info.local_apic_address_override = address_override->address;
        }
        offset += entry->length;
    }
    return offset == madt->header.length;
}

} // namespace wnix::acpi
