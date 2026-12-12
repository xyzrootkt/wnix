#include "embedded_assets.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

struct SdkPaths {
    std::filesystem::path cmake_directory;
    std::filesystem::path include_directory;
};

std::string shell_quote(const std::filesystem::path& path) {
    std::string result = "'";
    std::string value = path.string();
    size_t position = 0;
    while ((position = value.find('\'', position)) != std::string::npos) {
        value.replace(position, 1, "'\\''");
        position += 4;
    }
    result += value;
    result += "'";
    return result;
}

bool valid_sdk_paths(const SdkPaths& paths) {
    const std::filesystem::path main_module = paths.cmake_directory / "WNIX.cmake";
    const std::filesystem::path flanterm_module = paths.cmake_directory / "WNIXFlanterm.cmake";
    if (!std::filesystem::is_regular_file(main_module) ||
        !std::filesystem::is_regular_file(flanterm_module) ||
        !std::filesystem::is_directory(paths.include_directory)) {
        return false;
    }
    std::ifstream flanterm(flanterm_module);
    if (!flanterm) {
        return false;
    }
    std::string flanterm_content((std::istreambuf_iterator<char>(flanterm)),
                                 std::istreambuf_iterator<char>());
    return flanterm_content.find("function(wnix_enable_flanterm target) if") == std::string::npos &&
           flanterm_content.find("${ flanterm_sources") == std::string::npos;
}

SdkPaths find_sdk_paths() {
    std::vector<SdkPaths> candidates;

    if (const char* cmake_directory = std::getenv("WNIX_SDK_CMAKE_DIR")) {
        if (const char* include_directory = std::getenv("WNIX_SDK_INCLUDE_DIR")) {
            candidates.push_back({cmake_directory, include_directory});
        }
    }
    std::filesystem::path ancestor = std::filesystem::current_path();
    for (int depth = 0; depth < 6 && !ancestor.empty();
         ++depth, ancestor = ancestor.parent_path()) {
        candidates.push_back({ancestor / "cmake", ancestor / "kernel/include"});
    }

    try {
        const std::filesystem::path executable = std::filesystem::canonical("/proc/self/exe");
        candidates.push_back({executable.parent_path().parent_path() / "share/wnix/cmake",
                              executable.parent_path().parent_path() / "include"});
        std::filesystem::path ancestor = executable.parent_path();
        for (int depth = 0; depth < 6 && !ancestor.empty();
             ++depth, ancestor = ancestor.parent_path()) {
            candidates.push_back({ancestor / "cmake", ancestor / "kernel/include"});
        }
    } catch (const std::filesystem::filesystem_error&) {
    }

    if (const char* install_prefix = std::getenv("WNIX_INSTALL_PREFIX")) {
        candidates.push_back({std::filesystem::path(install_prefix) / "share/wnix/cmake",
                              std::filesystem::path(install_prefix) / "include"});
    }
    if (const char* home = std::getenv("HOME")) {
        candidates.push_back({std::filesystem::path(home) / ".local/share/wnix/share/wnix/cmake",
                              std::filesystem::path(home) / ".local/share/wnix/include"});
    }

    for (const SdkPaths& candidate : candidates) {
        if (valid_sdk_paths(candidate)) {
            return candidate;
        }
    }
    throw std::runtime_error("wnix SDK is not installed; set WNIX_SDK_CMAKE_DIR and "
                             "WNIX_SDK_INCLUDE_DIR");
}

std::string decode_hex(std::string_view hex) {
    if (hex.size() % 2 != 0) {
        throw std::runtime_error("embedded asset has invalid hexadecimal data");
    }

    std::string result;
    result.reserve(hex.size() / 2);
    for (size_t index = 0; index < hex.size(); index += 2) {
        const auto digit = [](char value) -> unsigned char {
            if (value >= '0' && value <= '9') {
                return static_cast<unsigned char>(value - '0');
            }
            if (value >= 'a' && value <= 'f') {
                return static_cast<unsigned char>(value - 'a' + 10);
            }
            throw std::runtime_error("embedded asset has invalid hexadecimal data");
        };
        const unsigned char byte =
            static_cast<unsigned char>((digit(hex[index]) << 4U) | digit(hex[index + 1]));
        result.push_back(static_cast<char>(byte));
    }
    return result;
}

std::set<std::string> available_templates() {
    std::set<std::string> names;
    constexpr std::string_view prefix = "templates/";

    for (const auto& asset : wnix_cli::assets) {
        const std::string_view path(asset.path);
        if (!path.starts_with(prefix)) {
            continue;
        }

        const size_t end = path.find('/', prefix.size());
        if (end != std::string_view::npos) {
            names.emplace(path.substr(prefix.size(), end - prefix.size()));
        }
    }
    return names;
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

bool valid_project_name(std::string_view name) {
    if (name.empty()) {
        return false;
    }

    for (const char character : name) {
        if (!((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
              (character >= '0' && character <= '9') || character == '_' || character == '-')) {
            return false;
        }
    }
    return true;
}

void replace_all(std::string& content, std::string_view placeholder, std::string_view replacement) {
    size_t position = 0;
    while ((position = content.find(placeholder, position)) != std::string::npos) {
        content.replace(position, placeholder.size(), replacement);
        position += replacement.size();
    }
}

void replace_template_variables(std::string& content, std::string_view name) {
    std::string snake_name;
    std::string upper_name;
    std::string title_name;
    bool capitalize = true;
    for (const char character : name) {
        if (character == '-' || character == '_') {
            snake_name.push_back('_');
            upper_name.push_back('_');
            title_name.push_back(' ');
            capitalize = true;
            continue;
        }

        const auto value = static_cast<unsigned char>(character);
        snake_name.push_back(static_cast<char>(std::tolower(value)));
        upper_name.push_back(static_cast<char>(std::toupper(value)));
        title_name.push_back(static_cast<char>(capitalize ? std::toupper(value) : value));
        capitalize = false;
    }

    const std::pair<std::string_view, std::string_view> variables[] = {
        {"@PROJECT_NAME_SNAKE@", snake_name},
        {"@PROJECT_NAME_UPPER@", upper_name},
        {"@PROJECT_NAME_TITLE@", title_name},
        {"@PROJECT_NAME@", name}};
    for (const auto& [placeholder, value] : variables) {
        replace_all(content, placeholder, value);
    }
}

int list_templates() {
    for (const auto& name : available_templates()) {
        std::cout << name << '\n';
    }
    return 0;
}

int update_sdk() {
    if (!std::filesystem::is_regular_file("CMakeLists.txt")) {
        throw std::runtime_error("run this command from a wnix project directory");
    }
    const SdkPaths sdk = find_sdk_paths();
    std::cout << "Using wnix SDK:\n"
              << "  CMake:  " << sdk.cmake_directory << "\n"
              << "  Headers:" << sdk.include_directory << "\n";
    return 0;
}

int create_project(std::string_view name, std::string_view requested_template,
                   const std::filesystem::path& output, bool initialize_git) {
    if (!valid_project_name(name)) {
        throw std::invalid_argument("project name must contain only letters, numbers, '_' or '-'");
    }

    const auto templates = available_templates();
    const std::string wanted = lowercase(std::string(requested_template));
    const auto template_it =
        std::find_if(templates.begin(), templates.end(), [&wanted](const std::string& candidate) {
            return lowercase(candidate) == wanted;
        });
    if (template_it == templates.end()) {
        std::string names;
        for (const auto& template_name : templates) {
            if (!names.empty()) {
                names += ", ";
            }
            names += template_name;
        }
        throw std::invalid_argument("unknown template '" + std::string(requested_template) +
                                    "'. Available templates: " + names);
    }

    std::filesystem::create_directories(output);
    const std::filesystem::path destination =
        std::filesystem::absolute(output / std::string(name)).lexically_normal();
    if (std::filesystem::exists(destination)) {
        throw std::runtime_error("destination already exists: " + destination.string());
    }
    std::filesystem::create_directories(destination);

    const std::string template_prefix = "templates/" + *template_it + "/";
    size_t written_files = 0;
    for (const auto& asset : wnix_cli::assets) {
        const std::string_view asset_path(asset.path);
        std::filesystem::path relative_path;
        if (asset_path.starts_with(template_prefix)) {
            relative_path = asset_path.substr(template_prefix.size());
        } else {
            continue;
        }

        std::string content = decode_hex(asset.hex);
        replace_template_variables(content, name);

        const std::filesystem::path destination_path = destination / relative_path;
        std::filesystem::create_directories(destination_path.parent_path());
        std::ofstream file(destination_path, std::ios::binary);
        if (!file) {
            throw std::runtime_error("cannot create file: " + destination_path.string());
        }
        file.write(content.data(), static_cast<std::streamsize>(content.size()));
        if (!file) {
            throw std::runtime_error("cannot write file: " + destination_path.string());
        }
        ++written_files;
    }

    if (written_files == 0) {
        throw std::runtime_error("selected template contains no files");
    }

    if (initialize_git) {
        const auto original_directory = std::filesystem::current_path();
        std::error_code directory_error;
        std::filesystem::current_path(destination, directory_error);
        if (directory_error) {
            throw std::runtime_error("cannot enter project directory: " +
                                     directory_error.message());
        }

        const int git_status = std::system("git init --quiet");
        std::filesystem::current_path(original_directory, directory_error);
        if (directory_error) {
            throw std::runtime_error("cannot restore working directory: " +
                                     directory_error.message());
        }
        if (git_status != 0) {
            throw std::runtime_error("git init failed; install Git or pass --no-git");
        }
    }

    std::cout << "Created " << destination << " from template " << *template_it;
    if (initialize_git) {
        std::cout << " with Git initialized";
    }
    std::cout << '\n';
    return 0;
}

std::filesystem::path build_kernel_elf() {
    if (!std::filesystem::is_regular_file("CMakeLists.txt")) {
        throw std::runtime_error("run this command from a kernel project directory");
    }
    const SdkPaths sdk = find_sdk_paths();
    const std::string configure = "cmake -S . -B build "
                                  "-DWNIX_SDK_CMAKE_DIR=" +
                                  shell_quote(sdk.cmake_directory) +
                                  " -DWNIX_SDK_INCLUDE_DIR=" + shell_quote(sdk.include_directory);
    if (std::system(configure.c_str()) != 0) {
        throw std::runtime_error("CMake configuration failed");
    }
    if (std::system("cmake --build build") != 0) {
        throw std::runtime_error("kernel build failed");
    }

    std::vector<std::filesystem::path> elf_files;
    const std::filesystem::path iso_root = "build/wnix-iso-root";
    for (auto entry = std::filesystem::recursive_directory_iterator("build");
         entry != std::filesystem::recursive_directory_iterator(); ++entry) {
        if (entry->is_directory() && entry->path() == iso_root) {
            entry.disable_recursion_pending();
            continue;
        }
        if (entry->is_regular_file() && entry->path().extension() == ".elf") {
            elf_files.push_back(entry->path());
        }
    }
    if (elf_files.size() != 1) {
        throw std::runtime_error("expected one kernel ELF under build/, found " +
                                 std::to_string(elf_files.size()));
    }
    return elf_files.front();
}

std::filesystem::path find_limine_directory() {
    std::vector<std::filesystem::path> candidates;
    if (const char* configured_directory = std::getenv("WNIX_LIMINE_DIR")) {
        if (*configured_directory != '\0') {
            candidates.emplace_back(configured_directory);
        }
    }
    if (const char* home = std::getenv("HOME")) {
        if (*home != '\0') {
            candidates.emplace_back(std::filesystem::path(home) / ".local/share/wnix/limine");
        }
    }

    constexpr const char* bootloader_files[] = {"limine-bios.sys", "limine-bios-cd.bin",
                                                "limine-uefi-cd.bin"};
    for (const auto& candidate : candidates) {
        const bool complete =
            std::all_of(std::begin(bootloader_files), std::end(bootloader_files),
                        [&candidate](const char* file) {
                            return std::filesystem::is_regular_file(candidate / file);
                        });
        if (complete) {
            return candidate;
        }
    }

    throw std::runtime_error(
        "Limine v11.x-binary files were not found; use nix develop or set WNIX_LIMINE_DIR");
}

void copy_writable_file(const std::filesystem::path& source,
                        const std::filesystem::path& destination) {
    if (std::filesystem::exists(destination)) {
        std::filesystem::permissions(destination, std::filesystem::perms::owner_write,
                                     std::filesystem::perm_options::add);
    }
    std::filesystem::copy_file(source, destination,
                               std::filesystem::copy_options::overwrite_existing);
    std::filesystem::permissions(destination, std::filesystem::perms::owner_write,
                                 std::filesystem::perm_options::add);
}

int build_elf() {
    const auto elf = build_kernel_elf();
    std::cout << "Built " << elf << '\n';
    return 0;
}

int build_iso() {
    const auto limine_directory = find_limine_directory();
    const auto elf = build_kernel_elf();
    const std::filesystem::path iso_root = "build/wnix-iso-root";
    const std::filesystem::path boot_directory = iso_root / "boot";

    std::filesystem::create_directories(boot_directory / "grub");
    copy_writable_file(elf, boot_directory / "kernel.elf");
    if (std::filesystem::is_regular_file("limine.conf")) {
        copy_writable_file("limine.conf", iso_root / "limine.conf");
    } else {
        const auto config_path = iso_root / "limine.conf";
        std::ofstream config(config_path);
        if (!config) {
            throw std::runtime_error("failed to create default Limine config at " +
                                     config_path.string());
        }
        config << "timeout: 3\n\n/" << elf.stem().string() << "\n    protocol: limine\n"
               << "    path: boot():/boot/kernel.elf\n";
        if (!config) {
            throw std::runtime_error("failed to write default Limine config at " +
                                     config_path.string());
        }
        std::cout << "No limine.conf found; using a generated default boot entry for "
                  << elf.stem().string() << '\n';
    }
    for (const char* file : {"limine-bios.sys", "limine-bios-cd.bin", "limine-uefi-cd.bin"}) {
        copy_writable_file(limine_directory / file, iso_root / file);
    }

    if (std::system("xorriso -as mkisofs -R -r -J -b limine-bios-cd.bin "
                    "-no-emul-boot -boot-load-size 4 -boot-info-table "
                    "--efi-boot limine-uefi-cd.bin -efi-boot-part --efi-boot-image "
                    "--protective-msdos-label -o build/wnix.iso build/wnix-iso-root") != 0) {
        throw std::runtime_error("xorriso failed to create build/wnix.iso");
    }
    if (std::system("limine bios-install build/wnix.iso") != 0) {
        throw std::runtime_error("Limine BIOS installation failed; check that limine is on PATH");
    }

    const std::filesystem::path iso_path =
        std::filesystem::path("build") / (elf.stem().string() + ".iso");
    const std::filesystem::path temporary_iso = "build/wnix.iso";
    if (iso_path != temporary_iso) {
        if (std::filesystem::exists(iso_path)) {
            std::filesystem::remove(iso_path);
        }
        std::filesystem::rename(temporary_iso, iso_path);
    }

    std::cout << "Created " << iso_path << '\n';
    return 0;
}

int run_iso() {
    if (std::system("qemu-system-x86_64 --version >/dev/null 2>&1") != 0) {
        throw std::runtime_error("qemu-system-x86_64 was not found on PATH");
    }

    build_iso();
    const auto elf = build_kernel_elf();
    const std::filesystem::path iso =
        std::filesystem::path("build") / (elf.stem().string() + ".iso");
    if (!std::filesystem::is_regular_file(iso)) {
        throw std::runtime_error("expected bootable ISO not found: " + iso.string());
    }

    const std::string command = "qemu-system-x86_64 -cdrom " + shell_quote(iso) +
                                " -m 256M -serial stdio -monitor none -no-reboot";
    std::cout << "Running " << iso << '\n';
    if (std::system(command.c_str()) != 0) {
        throw std::runtime_error("QEMU exited with an error");
    }
    return 0;
}

int build_docs() {
    std::vector<std::filesystem::path> candidates;
    std::filesystem::path ancestor = std::filesystem::current_path();
    for (int depth = 0; depth < 6 && !ancestor.empty();
         ++depth, ancestor = ancestor.parent_path()) {
        candidates.push_back(ancestor / "docs/Doxyfile");
    }
    if (const char* home = std::getenv("HOME")) {
        candidates.push_back(std::filesystem::path(home) /
                             ".local/share/wnix/share/wnix/docs/Doxyfile");
    }

    std::filesystem::path config;
    for (const auto& candidate : candidates) {
        if (std::filesystem::is_regular_file(candidate)) {
            config = candidate;
            break;
        }
    }
    if (config.empty()) {
        throw std::runtime_error("Doxygen configuration not found");
    }
    if (std::system("doxygen --version >/dev/null 2>&1") != 0) {
        throw std::runtime_error("doxygen is not installed");
    }
    const std::string command = "doxygen " + shell_quote(config);
    if (std::system(command.c_str()) != 0) {
        throw std::runtime_error("Doxygen documentation build failed");
    }
    std::cout << "Built documentation: build/docs/html/index.html\n";
    return 0;
}

void print_usage(std::ostream& output) {
    output << "usage:\n"
           << "  wnix templates\n"
           << "  wnix new NAME --template TEMPLATE [--output DIRECTORY] [--no-git]\n"
           << "  wnix update\n"
           << "  wnix elf\n"
           << "  wnix iso\n"
           << "  wnix run\n"
           << "  wnix docs\n";
}

int run(int argc, char** argv) {
    if (argc == 2 && (std::string_view(argv[1]) == "--help" || std::string_view(argv[1]) == "-h")) {
        print_usage(std::cout);
        return 0;
    }

    if (argc == 2 && std::string_view(argv[1]) == "templates") {
        return list_templates();
    }
    if (argc == 2 && std::string_view(argv[1]) == "update") {
        return update_sdk();
    }
    if (argc == 2 && std::string_view(argv[1]) == "elf") {
        return build_elf();
    }
    if (argc == 2 && std::string_view(argv[1]) == "iso") {
        return build_iso();
    }
    if (argc == 2 && std::string_view(argv[1]) == "run") {
        return run_iso();
    }
    if (argc == 2 && std::string_view(argv[1]) == "docs") {
        return build_docs();
    }

    if (argc < 2 || std::string_view(argv[1]) != "new" || argc < 3) {
        print_usage(std::cerr);
        return 2;
    }

    const std::string_view name(argv[2]);
    std::string template_name;
    std::filesystem::path output = std::filesystem::current_path();
    bool initialize_git = true;
    for (int index = 3; index < argc; ++index) {
        const std::string_view option(argv[index]);
        if ((option == "--template" || option == "-t") && index + 1 < argc) {
            template_name = argv[++index];
        } else if ((option == "--output" || option == "-o") && index + 1 < argc) {
            output = argv[++index];
        } else if (option == "--no-git") {
            initialize_git = false;
        } else {
            print_usage(std::cerr);
            return 2;
        }
    }

    if (template_name.empty()) {
        print_usage(std::cerr);
        return 2;
    }
    return create_project(name, template_name, output, initialize_git);
}

} // namespace

int main(int argc, char** argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "wnix: " << error.what() << '\n';
        return 1;
    }
}
