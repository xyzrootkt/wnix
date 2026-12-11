#include <cstddef>
#include <cstdint>

extern "C" void* memcpy(void* destination, const void* source, std::size_t size) {
    auto* destination_bytes = static_cast<std::uint8_t*>(destination);
    const auto* source_bytes = static_cast<const std::uint8_t*>(source);
    for (std::size_t index = 0; index < size; ++index) {
        destination_bytes[index] = source_bytes[index];
    }
    return destination;
}

extern "C" void* memset(void* destination, int value, std::size_t size) {
    auto* destination_bytes = static_cast<std::uint8_t*>(destination);
    const auto byte_value = static_cast<std::uint8_t>(value);
    for (std::size_t index = 0; index < size; ++index) {
        destination_bytes[index] = byte_value;
    }
    return destination;
}

extern "C" std::size_t strlen(const char* text) {
    std::size_t length = 0;
    while (text[length] != '\0') {
        ++length;
    }
    return length;
}
