#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace wnix::fs {

enum class NodeType : std::uint8_t { file, directory };

class VirtualFileSystem {
  public:
    static constexpr std::size_t maximum_nodes = 64;
    static constexpr std::size_t maximum_path = 128;
    static constexpr std::size_t maximum_open_files = 16;

    /** Initializes the root directory and clears all open file slots. */
    bool initialize() noexcept {
        for (Node& node : nodes_) {
            node.used = false;
            node.type = NodeType::file;
            node.name[0] = '\0';
            node.data = nullptr;
            node.capacity = 0;
            node.size = 0;
        }
        for (OpenFile& file : open_files_) {
            file.used = false;
            file.node = maximum_nodes;
            file.offset = 0;
        }
        return create_directory("/");
    }

    bool create_directory(const char* path) noexcept {
        if (path == nullptr || !valid_path(path)) {
            return false;
        }
        if (find(path) != maximum_nodes) {
            return true;
        }
        const std::size_t node = allocate_node();
        if (node == maximum_nodes) {
            return false;
        }
        nodes_[node].used = true;
        nodes_[node].type = NodeType::directory;
        if (!copy_name(nodes_[node].name, path)) {
            nodes_[node].used = false;
            return false;
        }
        return true;
    }

    bool create_file(const char* path, std::uint8_t* data, std::size_t capacity,
                     std::size_t size = 0) noexcept {
        if (path == nullptr || !valid_path(path) || (data == nullptr && capacity != 0)) {
            return false;
        }
        if (find(path) != maximum_nodes) {
            return false;
        }
        const std::size_t node = allocate_node();
        if (node == maximum_nodes) {
            return false;
        }
        if (size > capacity) {
            return false;
        }
        nodes_[node].used = true;
        nodes_[node].type = NodeType::file;
        nodes_[node].data = data;
        nodes_[node].capacity = capacity;
        nodes_[node].size = size;
        if (!copy_name(nodes_[node].name, path)) {
            nodes_[node].used = false;
            return false;
        }
        return true;
    }

    int open(const char* path) noexcept {
        if (path == nullptr) {
            return -1;
        }
        const std::size_t node = find(path);
        if (node == maximum_nodes || nodes_[node].type != NodeType::file) {
            return -1;
        }
        for (std::size_t index = 0; index < maximum_open_files; ++index) {
            if (!open_files_[index].used) {
                open_files_[index].used = true;
                open_files_[index].node = node;
                open_files_[index].offset = 0;
                return static_cast<int>(index);
            }
        }
        return -1;
    }

    bool close(int handle) noexcept {
        if (handle < 0 || static_cast<std::size_t>(handle) >= maximum_open_files) {
            return false;
        }
        OpenFile& file = open_files_[static_cast<std::size_t>(handle)];
        if (!file.used) {
            return false;
        }
        file.used = false;
        file.node = maximum_nodes;
        file.offset = 0;
        return true;
    }

    std::size_t read(int handle, std::uint8_t* buffer, std::size_t size) noexcept {
        if (!valid_handle(handle) || buffer == nullptr) {
            return 0;
        }
        OpenFile& file = open_files_[static_cast<std::size_t>(handle)];
        Node& node = nodes_[file.node];
        if (node.data == nullptr || file.offset >= node.size) {
            return 0;
        }
        const std::size_t remaining = node.size - file.offset;
        const std::size_t count = size < remaining ? size : remaining;
        for (std::size_t index = 0; index < count; ++index) {
            buffer[index] = node.data[file.offset + index];
        }
        file.offset += count;
        return count;
    }

    std::size_t write(int handle, const std::uint8_t* buffer, std::size_t size) noexcept {
        if (!valid_handle(handle) || buffer == nullptr) {
            return 0;
        }
        OpenFile& file = open_files_[static_cast<std::size_t>(handle)];
        Node& node = nodes_[file.node];
        if (node.data == nullptr) {
            return 0;
        }
        if (file.offset >= node.capacity) {
            return 0;
        }
        const std::size_t remaining = node.capacity - file.offset;
        const std::size_t count = size < remaining ? size : remaining;
        for (std::size_t index = 0; index < count; ++index) {
            node.data[file.offset + index] = buffer[index];
        }
        file.offset += count;
        if (file.offset > node.size) {
            node.size = file.offset;
        }
        return count;
    }

    bool seek(int handle, std::size_t offset) noexcept {
        if (!valid_handle(handle)) {
            return false;
        }
        OpenFile& file = open_files_[static_cast<std::size_t>(handle)];
        if (offset > nodes_[file.node].size) {
            return false;
        }
        file.offset = offset;
        return true;
    }

    std::size_t size(const char* path) const noexcept {
        const std::size_t node = find(path);
        return node == maximum_nodes ? 0 : nodes_[node].size;
    }

  private:
    struct Node {
        bool used;
        NodeType type;
        char name[maximum_path];
        std::uint8_t* data;
        std::size_t capacity;
        std::size_t size;
    };

    struct OpenFile {
        bool used;
        std::size_t node;
        std::size_t offset;
    };

    Node nodes_[maximum_nodes]{};
    OpenFile open_files_[maximum_open_files]{};

    static bool valid_path(const char* path) noexcept {
        if (path[0] == '\0') {
            return false;
        }
        std::size_t length = 0;
        while (path[length] != '\0') {
            if (++length >= maximum_path) {
                return false;
            }
        }
        return path[0] == '/' || length == 0;
    }

    bool copy_name(char (&destination)[maximum_path], const char* source) const noexcept {
        std::size_t index = 0;
        while (source[index] != '\0' && index + 1 < maximum_path) {
            destination[index] = source[index];
            ++index;
        }
        destination[index] = '\0';
        return source[index] == '\0';
    }

    std::size_t allocate_node() noexcept {
        for (std::size_t index = 0; index < maximum_nodes; ++index) {
            if (!nodes_[index].used) {
                return index;
            }
        }
        return maximum_nodes;
    }

    std::size_t find(const char* path) const noexcept {
        if (path == nullptr) {
            return maximum_nodes;
        }
        for (std::size_t index = 0; index < maximum_nodes; ++index) {
            if (nodes_[index].used && std::strcmp(nodes_[index].name, path) == 0) {
                return index;
            }
        }
        return maximum_nodes;
    }

    bool valid_handle(int handle) const noexcept {
        return handle >= 0 && static_cast<std::size_t>(handle) < maximum_open_files &&
               open_files_[static_cast<std::size_t>(handle)].used &&
               open_files_[static_cast<std::size_t>(handle)].node < maximum_nodes;
    }
};

} // namespace wnix::fs
