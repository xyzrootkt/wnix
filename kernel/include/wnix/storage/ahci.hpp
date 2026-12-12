#pragma once

#include <cstddef>
#include <cstdint>

namespace wnix::storage {

struct AhciHbaPort {
    volatile std::uint32_t clb;
    volatile std::uint32_t clbu;
    volatile std::uint32_t fb;
    volatile std::uint32_t fbu;
    volatile std::uint32_t is;
    volatile std::uint32_t ie;
    volatile std::uint32_t cmd;
    volatile std::uint32_t reserved0;
    volatile std::uint32_t tfd;
    volatile std::uint32_t sig;
    volatile std::uint32_t ssts;
    volatile std::uint32_t sctl;
    volatile std::uint32_t serr;
    volatile std::uint32_t sact;
    volatile std::uint32_t ci;
    volatile std::uint32_t sntf;
    volatile std::uint32_t fbs;
    volatile std::uint32_t reserved1[11];
};

struct AhciHbaMemory {
    volatile std::uint32_t capability;
    volatile std::uint32_t global_host_control;
    volatile std::uint32_t interrupt_status;
    volatile std::uint32_t ports_implemented;
    volatile std::uint32_t version;
    volatile std::uint32_t ccc_control;
    volatile std::uint32_t ccc_ports;
    volatile std::uint32_t em_location;
    volatile std::uint32_t em_control;
    volatile std::uint32_t capability2;
    volatile std::uint32_t bios_handoff;
    volatile std::uint32_t reserved[52];
    AhciHbaPort ports[32];
};

struct AhciCommandHeader {
    std::uint16_t flags;
    std::uint16_t prdt_length;
    volatile std::uint32_t prdt_bytes;
    std::uint32_t command_table_address;
    std::uint32_t command_table_address_upper;
    std::uint32_t reserved[4];
};

struct AhciPrdtEntry {
    std::uint32_t data_address;
    std::uint32_t data_address_upper;
    std::uint32_t reserved;
    std::uint32_t description;
};

class AhciPort {
  public:
    /** One AHCI port backed by caller-mapped command and FIS structures. */
    AhciPort() = default;

    bool initialize(std::uintptr_t hba_address, std::uint32_t port_index,
                    std::uintptr_t command_list_address, std::uintptr_t received_fis_address,
                    std::uintptr_t command_table_address) noexcept {
        if (hba_address == 0 || port_index >= 32 || command_list_address == 0 ||
            received_fis_address == 0 || command_table_address == 0) {
            return false;
        }
        hba_ = reinterpret_cast<volatile AhciHbaMemory*>(hba_address);
        port_ = &hba_->ports[port_index];
        port_index_ = port_index;

        stop();
        port_->clb = static_cast<std::uint32_t>(command_list_address);
        port_->clbu = static_cast<std::uint32_t>(command_list_address >> 32U);
        port_->fb = static_cast<std::uint32_t>(received_fis_address);
        port_->fbu = static_cast<std::uint32_t>(received_fis_address >> 32U);
        port_->serr = 0xffffffffU;
        port_->is = 0xffffffffU;
        port_->ie = 0xffffffffU;
        command_table_address_ = command_table_address;
        start();

        return is_active();
    }

    bool is_active() const noexcept {
        if (port_ == nullptr) {
            return false;
        }
        const std::uint32_t status = port_->ssts & 0x0fU;
        return status == 3 && ((port_->ssts >> 8U) & 0xfU) != 0;
    }

    std::uint32_t signature() const noexcept {
        return port_ == nullptr ? 0 : port_->sig;
    }

    bool read_sectors(std::uint64_t lba, std::uint32_t count, void* buffer) noexcept {
        if (buffer == nullptr) {
            return false;
        }
        return issue_sectors(lba, count, reinterpret_cast<std::uintptr_t>(buffer), false);
    }

    bool write_sectors(std::uint64_t lba, std::uint32_t count, const void* buffer) noexcept {
        if (buffer == nullptr) {
            return false;
        }
        return issue_sectors(lba, count,
                             reinterpret_cast<std::uintptr_t>(const_cast<void*>(buffer)), true);
    }

  private:
    volatile AhciHbaMemory* hba_ = nullptr;
    volatile AhciHbaPort* port_ = nullptr;
    std::uint32_t port_index_ = 32;
    std::uintptr_t command_table_address_ = 0;

    void stop() noexcept {
        if (port_ == nullptr) {
            return;
        }
        port_->cmd &= ~0x0001U;
        port_->cmd &= ~0x0010U;
        for (std::size_t index = 0; index < 100000; ++index) {
            if ((port_->cmd & 0x8000U) == 0 && (port_->cmd & 0x4000U) == 0) {
                break;
            }
        }
    }

    void start() noexcept {
        if (port_ == nullptr) {
            return;
        }
        for (std::size_t index = 0; index < 100000; ++index) {
            if ((port_->cmd & 0x8000U) == 0) {
                break;
            }
        }
        port_->cmd |= 0x0010U;
        port_->cmd |= 0x0001U;
    }

    bool wait_ready(bool writing) noexcept {
        for (std::size_t index = 0; index < 1000000; ++index) {
            const std::uint32_t status = port_->tfd;
            if ((status & 0x80U) == 0 && (!writing || (status & 0x08U) != 0)) {
                return (status & 0x01U) == 0;
            }
        }
        return false;
    }

    bool issue_sectors(std::uint64_t lba, std::uint32_t count, std::uintptr_t buffer_address,
                       bool writing) noexcept {
        if (port_ == nullptr || count == 0 || count > 255 || lba > 0xfffffffU ||
            command_table_address_ == 0) {
            return false;
        }

        for (std::size_t index = 0; index < 1000000; ++index) {
            if ((port_->tfd & 0x88U) == 0) {
                break;
            }
            if (index + 1 == 1000000) {
                return false;
            }
        }

        port_->is = 0xffffffffU;
        port_->ci = 0;
        auto* command_list =
            reinterpret_cast<volatile AhciCommandHeader*>(static_cast<std::uintptr_t>(port_->clb));
        volatile AhciCommandHeader& header = command_list[0];
        header.flags = static_cast<std::uint16_t>(0x5U | (writing ? 0x40U : 0U));
        header.prdt_length = 1;
        header.prdt_bytes = 0;
        header.command_table_address = static_cast<std::uint32_t>(command_table_address_);
        header.command_table_address_upper =
            static_cast<std::uint32_t>(command_table_address_ >> 32U);

        auto* fis = reinterpret_cast<volatile std::uint8_t*>(command_table_address_);
        for (std::size_t index = 0; index < 64; ++index) {
            fis[index] = 0;
        }
        fis[0] = 0x27;
        fis[1] = 0x80;
        fis[2] = writing ? 0x35 : 0x25;
        fis[4] = static_cast<std::uint8_t>(lba);
        fis[5] = static_cast<std::uint8_t>(lba >> 8U);
        fis[6] = static_cast<std::uint8_t>(lba >> 16U);
        fis[7] = 0x40;
        fis[8] = static_cast<std::uint8_t>(lba >> 24U);
        fis[12] = static_cast<std::uint8_t>(count);
        fis[13] = static_cast<std::uint8_t>(count >> 8U);

        auto* prdt = reinterpret_cast<volatile AhciPrdtEntry*>(command_table_address_ + 128);
        prdt->data_address = static_cast<std::uint32_t>(buffer_address);
        prdt->data_address_upper = static_cast<std::uint32_t>(buffer_address >> 32U);
        prdt->reserved = 0;
        prdt->description = static_cast<std::uint32_t>(count * 512U - 1U);

        header.prdt_bytes = 0;
        if (!wait_ready(writing)) {
            return false;
        }
        port_->ci = 1;
        for (std::size_t index = 0; index < 1000000; ++index) {
            if ((port_->ci & 1U) == 0) {
                return (port_->is & 0x40000000U) == 0;
            }
            if ((port_->is & 0x04000000U) != 0) {
                return false;
            }
        }
        return false;
    }
};

class AhciController {
  public:
    /** Initializes a memory-mapped AHCI host bus adapter. */
    bool initialize(std::uintptr_t hba_address) noexcept {
        if (hba_address == 0) {
            return false;
        }
        hba_ = reinterpret_cast<volatile AhciHbaMemory*>(hba_address);
        hba_->global_host_control |= 0x80000000U;
        hba_->global_host_control |= 0x00000002U;
        return (hba_->ports_implemented & 0xffffffffU) != 0;
    }

    std::uint32_t ports_implemented() const noexcept {
        return hba_ == nullptr ? 0 : hba_->ports_implemented;
    }

    bool port(std::uint32_t index, AhciPort& result) const noexcept {
        if (hba_ == nullptr || index >= 32 || ((hba_->ports_implemented & (1U << index)) == 0)) {
            return false;
        }
        const volatile AhciHbaPort& port = hba_->ports[index];
        if (port.clb == 0 || port.fb == 0) {
            return false;
        }
        return result.initialize(reinterpret_cast<std::uintptr_t>(hba_), index, port.clb, port.fb,
                                 port.clb + 1024);
    }

    bool port(std::uint32_t index, AhciPort& result, std::uintptr_t command_list_address,
              std::uintptr_t received_fis_address,
              std::uintptr_t command_table_address) const noexcept {
        if (hba_ == nullptr || index >= 32 || ((hba_->ports_implemented & (1U << index)) == 0)) {
            return false;
        }
        return result.initialize(reinterpret_cast<std::uintptr_t>(hba_), index,
                                 command_list_address, received_fis_address, command_table_address);
    }

  private:
    volatile AhciHbaMemory* hba_ = nullptr;
};

} // namespace wnix::storage
