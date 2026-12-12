#include <wnix/arch/x86_64/interrupts.hpp>
#if defined(__x86_64__)
#include <wnix/arch/x86_64/port_io.hpp>
#include <wnix/arch/x86_64/serial.hpp>
#include <wnix/debug/panic.hpp>
#endif
#include <wnix/acpi/acpi.hpp>
#include <wnix/arch/x86_64/timer.hpp>
#include <wnix/fs/vfs.hpp>
#include <wnix/limine.h>
#include <wnix/memory/limine_memory_map.hpp>
#include <wnix/memory/page_allocator.hpp>
#include <wnix/storage/ahci.hpp>
#include <wnix/vga_text.hpp>

#include <stddef.h>
#include <stdint.h>

static_assert(static_cast<uint8_t>(wnix::arch::x86_64::ExceptionVector::page_fault) == 14);
static_assert(offsetof(wnix::arch::x86_64::InterruptFrame, vector) == 15 * sizeof(uint64_t));
static_assert(sizeof(wnix::arch::x86_64::InterruptFrame) == 20 * sizeof(uint64_t));

#if defined(__x86_64__)
[[maybe_unused]] void compile_port_io_api() {
    const auto byte = wnix::arch::x86_64::in8(0x60);
    const auto word = wnix::arch::x86_64::in16(0x60);
    const auto dword = wnix::arch::x86_64::in32(0x60);
    wnix::arch::x86_64::out8(0x60, byte);
    wnix::arch::x86_64::out16(0x60, word);
    wnix::arch::x86_64::out32(0x60, dword);
    wnix::arch::x86_64::io_wait();
}

[[maybe_unused]] void compile_serial_api() {
    wnix::arch::x86_64::SerialPort serial;
    serial.initialize();
    serial.initialized();
    serial.write('x');
    serial.write("text");
    serial.writeln("line");
    serial.writeln();
    serial.write_hex(0x1234);
    serial.write_decimal(1234);
}
#endif

int main() {
    uint16_t cells[wnix::VgaTextMode::width * wnix::VgaTextMode::height] = {};
    wnix::VgaTextMode screen(cells);
    screen.clear();
    if (cells[0] !=
        wnix::VgaTextMode::make_cell(' ', wnix::VgaColor::light_gray, wnix::VgaColor::black)) {
        return 1;
    }
    if (!screen.put(79, 24, 'X', wnix::VgaColor::yellow) ||
        cells[wnix::VgaTextMode::width * wnix::VgaTextMode::height - 1] !=
            wnix::VgaTextMode::make_cell('X', wnix::VgaColor::yellow, wnix::VgaColor::black)) {
        return 2;
    }
    if (screen.put(80, 0, 'X') || screen.write(78, 0, "abc") != 2) {
        return 3;
    }

    uint8_t bitmap[2] = {};
    wnix::memory::PageAllocator allocator;
    constexpr uintptr_t base = 0x100000;
    constexpr uintptr_t page_size = wnix::memory::PageAllocator::page_size;

    if (!allocator.initialize(base, 12, bitmap, sizeof(bitmap)) ||
        !allocator.add_region(base + page_size, page_size * 8) ||
        !allocator.reserve_region(base + page_size * 3 + 10, 4)) {
        return 4;
    }
    if (allocator.page_count() != 12 || allocator.free_page_count() != 7) {
        return 5;
    }

    uintptr_t allocated = 0;
    if (!allocator.allocate(allocated) || allocated != base + page_size ||
        !allocator.release(allocated) || allocator.release(allocated) ||
        !allocator.allocate(allocated) || allocated != base + page_size) {
        return 6;
    }
    for (size_t i = 0; i < 6; ++i) {
        if (!allocator.allocate(allocated)) {
            return 7;
        }
    }
    if (allocator.allocate(allocated) || allocator.release(base + page_size * 12)) {
        return 8;
    }

    uint8_t too_small[1] = {};
    if (allocator.initialize(base, 12, too_small, sizeof(too_small))) {
        return 9;
    }

    constexpr size_t map_page_count = 8;
    uint8_t map_bitmap[1] = {};
    wnix::memory::PageAllocator map_allocator;
    if (!map_allocator.initialize(base, map_page_count, map_bitmap, sizeof(map_bitmap))) {
        return 10;
    }

    limine_memmap_entry usable_before{base - page_size, page_size * 4, LIMINE_MEMMAP_USABLE};
    limine_memmap_entry reserved{base + page_size * 3, page_size * 2, LIMINE_MEMMAP_RESERVED};
    limine_memmap_entry unaligned_usable{base + page_size * 5 + 128, page_size * 2,
                                         LIMINE_MEMMAP_USABLE};
    limine_memmap_entry usable_after{base + page_size * 7, page_size * 2, LIMINE_MEMMAP_USABLE};
    limine_memmap_entry* entries[] = {&usable_before, &reserved, &unaligned_usable, &usable_after};
    limine_memmap_response memory_map{.revision = 0, .entry_count = 4, .entries = entries};
    if (!wnix::memory::add_limine_usable_regions(map_allocator, memory_map) ||
        map_allocator.free_page_count() != 5) {
        return 11;
    }

    constexpr uintptr_t expected_pages[] = {base, base + page_size, base + page_size * 2,
                                            base + page_size * 6, base + page_size * 7};
    for (const uintptr_t expected : expected_pages) {
        if (!map_allocator.allocate(allocated) || allocated != expected) {
            return 12;
        }
    }
    if (map_allocator.allocate(allocated)) {
        return 13;
    }

    uint8_t invalid_map_bitmap[1] = {};
    wnix::memory::PageAllocator invalid_map_allocator;
    if (!invalid_map_allocator.initialize(base, map_page_count, invalid_map_bitmap,
                                          sizeof(invalid_map_bitmap))) {
        return 14;
    }
    limine_memmap_entry* invalid_entries[] = {&usable_before, nullptr};
    limine_memmap_response invalid_map{.revision = 0, .entry_count = 2, .entries = invalid_entries};
    if (wnix::memory::add_limine_usable_regions(invalid_map_allocator, invalid_map) ||
        invalid_map_allocator.free_page_count() != 0) {
        return 15;
    }

    limine_memmap_entry overflow{UINT64_MAX - 8, 16, LIMINE_MEMMAP_USABLE};
    limine_memmap_entry* overflow_entries[] = {&overflow};
    limine_memmap_response overflow_map{
        .revision = 0, .entry_count = 1, .entries = overflow_entries};
    if (wnix::memory::add_limine_usable_regions(invalid_map_allocator, overflow_map) ||
        invalid_map_allocator.free_page_count() != 0) {
        return 16;
    }

    wnix::fs::VirtualFileSystem vfs;
    if (!vfs.initialize() || !vfs.create_directory("/boot") ||
        !vfs.create_file("/boot/message", nullptr, 0)) {
        return 17;
    }
    uint8_t file_buffer[8] = {};
    if (!vfs.create_file("/hello.txt", file_buffer, sizeof(file_buffer)) ||
        vfs.open("/missing") >= 0) {
        return 18;
    }
    const int file = vfs.open("/hello.txt");
    const uint8_t content[] = {'w', 'n', 'i', 'x'};
    if (file < 0 || vfs.write(file, content, sizeof(content)) != sizeof(content) ||
        vfs.size("/hello.txt") != sizeof(content) || !vfs.seek(file, 0)) {
        return 19;
    }
    uint8_t read_buffer[8] = {};
    if (vfs.read(file, read_buffer, sizeof(read_buffer)) != sizeof(content) ||
        read_buffer[0] != 'w' || read_buffer[3] != 'x' || !vfs.close(file)) {
        return 20;
    }

    alignas(16) wnix::acpi::Xsdp rsdp{};
    rsdp.signature[0] = 'R';
    rsdp.signature[1] = 'S';
    rsdp.signature[2] = 'D';
    rsdp.signature[3] = ' ';
    rsdp.signature[4] = 'P';
    rsdp.signature[5] = 'T';
    rsdp.signature[6] = 'R';
    rsdp.signature[7] = ' ';
    rsdp.revision = 2;
    alignas(16) std::uint8_t rsdt_bytes[44] = {};
    auto& rsdt = *reinterpret_cast<wnix::acpi::DescriptionHeader*>(rsdt_bytes);
    rsdt.signature[0] = 'R';
    rsdt.signature[1] = 'S';
    rsdt.signature[2] = 'D';
    rsdt.signature[3] = 'T';
    rsdt.length = 44;
    rsdp.xsdt_address = reinterpret_cast<uintptr_t>(rsdt_bytes);
    rsdp.length = 56;

    alignas(16) std::uint8_t facp_bytes[36] = {};
    auto& facp = *reinterpret_cast<wnix::acpi::DescriptionHeader*>(facp_bytes);
    facp.signature[0] = 'F';
    facp.signature[1] = 'A';
    facp.signature[2] = 'C';
    facp.signature[3] = 'P';
    facp.length = 36;
    *reinterpret_cast<std::uint64_t*>(rsdt_bytes + 36) = reinterpret_cast<uintptr_t>(facp_bytes);

    uint8_t rsdp_total = 0;
    for (size_t index = 0; index < sizeof(wnix::acpi::Xsdp); ++index) {
        rsdp_total =
            static_cast<uint8_t>(rsdp_total + reinterpret_cast<const uint8_t*>(&rsdp)[index]);
    }
    rsdp.checksum = static_cast<uint8_t>(-rsdp_total);
    uint8_t rsdt_total = 0;
    for (size_t index = 0; index < rsdt.length; ++index) {
        rsdt_total = static_cast<uint8_t>(rsdt_total + rsdt_bytes[index]);
    }
    rsdt.checksum = static_cast<uint8_t>(-rsdt_total);
    uint8_t facp_total = 0;
    for (size_t index = 0; index < facp.length; ++index) {
        facp_total = static_cast<uint8_t>(facp_total + facp_bytes[index]);
    }
    facp.checksum = static_cast<uint8_t>(-facp_total);

    wnix::acpi::AcpiContext acpi;
    if (!acpi.initialize(reinterpret_cast<uintptr_t>(&rsdp)) || acpi.find_table("FACP") != &facp) {
        return 23;
    }

    alignas(16) std::uint8_t madt_bytes[64] = {};
    auto& madt = *reinterpret_cast<wnix::acpi::Madt*>(madt_bytes);
    madt.header.signature[0] = 'A';
    madt.header.signature[1] = 'P';
    madt.header.signature[2] = 'I';
    madt.header.signature[3] = 'C';
    madt.header.length = 64;
    madt.local_apic_address = 0xfee00000;
    madt.flags = 1;
    auto& processor = *reinterpret_cast<wnix::acpi::MadtLocalApic*>(madt_bytes + sizeof(madt));
    processor.type = 0;
    processor.length = sizeof(wnix::acpi::MadtLocalApic);
    processor.acpi_processor_id = 0;
    processor.apic_id = 2;
    processor.flags = 1;
    auto& io_apic = *reinterpret_cast<wnix::acpi::MadtIoApic*>(madt_bytes + sizeof(madt) +
                                                               sizeof(wnix::acpi::MadtLocalApic));
    io_apic.type = 1;
    io_apic.length = sizeof(wnix::acpi::MadtIoApic);
    io_apic.io_apic_id = 1;
    io_apic.address = 0xfec00000;
    io_apic.global_system_interrupt_base = 0;
    uint8_t madt_total = 0;
    for (size_t index = 0; index < madt.header.length; ++index) {
        madt_total = static_cast<uint8_t>(madt_total + madt_bytes[index]);
    }
    madt.header.checksum = static_cast<uint8_t>(-madt_total);

    wnix::acpi::MadtInfo madt_info;
    if (!wnix::acpi::enumerate_madt(&madt, madt_info)) {
        return 24;
    }
    if (madt_info.local_apic_address != 0xfee00000) {
        return 25;
    }
    if (madt_info.processor_count != 1 || madt_info.processor_apic_ids[0] != 2) {
        return 26;
    }
    if (madt_info.io_apic_count != 1 || madt_info.io_apic_addresses[0] != 0xfec00000) {
        return 21;
    }

    alignas(16) wnix::acpi::Hpet hpet{};
    hpet.header.signature[0] = 'H';
    hpet.header.signature[1] = 'P';
    hpet.header.signature[2] = 'E';
    hpet.header.signature[3] = 'T';
    hpet.header.length = sizeof(wnix::acpi::Hpet);
    hpet.base_address.address_space = 0;
    hpet.base_address.address = 0xfed00000;
    wnix::storage::AhciPort ahci_port;
    if (ahci_port.is_active() || ahci_port.signature() != 0 ||
        ahci_port.initialize(0, 0, 0, 0, 0)) {
        return 22;
    }

    return 0;
}
