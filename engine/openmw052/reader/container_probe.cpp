#include <btw_container.h>

#include <array>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
    void check(bool result, const char* message)
    {
        if (!result)
            throw std::runtime_error(std::string(message) + ": " + btw_container_last_error());
    }

    std::string utf8(const std::filesystem::path& path)
    {
        const auto value = path.u8string();
        return {value.begin(), value.end()};
    }
}

int main(int argc, char** argv) try
{
    if (argc != 2)
        return 2;
    const std::filesystem::path fixture = argv[1];
    const auto image = utf8(fixture / "new04.btw");
    const auto binding = utf8(fixture / "current.btwbind");
    btw_container* result = nullptr;
    check(btw_container_open_paths(image.c_str(), binding.c_str(), 0, &result) == BTW_OK,
        "Open the paired BTW fixture");
    const std::unique_ptr<btw_container, decltype(&btw_container_release)> container(result, btw_container_release);
    btw_file_info info{};
    constexpr char master[] = "Data Files/Morrowind.esm";
    check(btw_container_stat(container.get(), master, &info) == BTW_OK && info.size == 11, "Read master metadata");
    std::array<char, 8> bytes{};
    size_t read = 0;
    check(btw_container_read_at(container.get(), master, 5, bytes.data(), bytes.size(), &read) == BTW_OK
        && std::string_view(bytes.data(), read) == "master", "Read the verified master range");
    check(btw_container_verify_all(container.get()) == BTW_OK, "Verify all entries");

    result = nullptr;
    const auto wrong = utf8(fixture / "previous.btwbind");
    check(btw_container_open_paths(image.c_str(), wrong.c_str(), 0, &result) != BTW_OK && result == nullptr,
        "Reject a mismatched binding");
    std::cout << "Paired BTW container, range reads and binding rejection passed.\n";
    return 0;
}
catch (const std::exception& error)
{
    std::cerr << error.what() << '\n';
    return 1;
}
