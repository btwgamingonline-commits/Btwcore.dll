#include "../host/morrowind_data.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) try
{
    namespace fs = std::filesystem;
    if (argc != 2)
        return 2;
    const fs::path resources = fs::absolute(argv[1]);
    const auto bundled = resources / "vfs-mw";
    fs::create_directories(bundled / "scripts/omw");
    std::ofstream(bundled / "builtin.omwscripts") << "LOAD: scripts/omw/esmfallbacks.lua\n";
    std::ofstream(bundled / "scripts/omw/esmfallbacks.lua") << "-- fixture\n";

    const fs::path mod = resources / "legacy-data";
    fs::create_directories(mod);
    std::ofstream(mod / "builtin.omwscripts") << "MENU: scripts/omw/settings/menu.lua\n";
    std::vector<fs::path> paths{ mod };
    const std::vector<std::string> content{ "MORROWIND.ESM", "Addon.esp" };
    const auto manifest = BTW::Online::ensureMorrowindData(paths, resources, content);
    if (manifest != bundled / "builtin.omwscripts")
        throw std::runtime_error("Morrowind must load its engine manifest even if a mod shadows the file by name");
    BTW::Online::ensureMorrowindData(paths, resources, content);
    if (paths != std::vector<fs::path>{ bundled, mod })
        throw std::runtime_error("An old config must get the bundled directory exactly once, below configured data");

    paths = { mod, bundled };
    BTW::Online::ensureMorrowindData(paths, resources, content);
    if (paths != std::vector<fs::path>{ mod, bundled })
        throw std::runtime_error("The priority of an explicitly configured directory must be preserved");

    paths = { mod };
    if (!BTW::Online::ensureMorrowindData(paths, resources, { "example.omwgame" }).empty()
        || paths != std::vector<fs::path>{ mod })
        throw std::runtime_error("A different game must retain its data configuration");
    return 0;
}
catch (const std::exception& error)
{
    std::cerr << error.what() << '\n';
    return 1;
}
