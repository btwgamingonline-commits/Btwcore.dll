#include "../host/portable_config.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

int main(int argc, char** argv) try
{
    namespace fs = std::filesystem;
    if (argc != 2)
        return 2;
    const auto directory = fs::absolute(argv[1]);
    const auto profile = directory / "config";
    fs::create_directories(profile);
    std::ofstream(directory / "settings.cfg") << "legacy\n";
    std::ofstream(directory / "input_v3.xml") << "bindings\n";
    std::ofstream(directory / "tes3mp-client.cfg") << "connection\n";
    std::ofstream(directory / "openmw.log") << "old log\n";
    std::ofstream(profile / "settings.cfg") << "current\n";

    BTW::Online::preparePortableConfig(directory, profile);
    BTW::Online::preparePortableConfig(directory, profile);
    for (const auto& [name, expected] : { std::pair{ "settings.cfg", "current" },
             std::pair{ "input_v3.xml", "bindings" }, std::pair{ "tes3mp-client.cfg", "connection" } })
    {
        std::string value;
        std::getline(std::ifstream(profile / name), value);
        if (value != expected)
            throw std::runtime_error(std::string("Unexpected portable profile value in ") + name);
    }
    if (fs::exists(profile / "openmw.log"))
        throw std::runtime_error("A stale log was copied into the portable profile");
    return 0;
}
catch (const std::exception& error)
{
    std::cerr << error.what() << '\n';
    return 1;
}
