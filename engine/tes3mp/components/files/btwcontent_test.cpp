#include "btwcontent.hpp"
#include "collections.hpp"

#include <components/bsa/bsa_file.hpp>
#include <components/openmw-mp/Utils.hpp>
#include <components/vfs/manager.hpp>
#include <components/vfs/registerarchives.hpp>

// Use the original SDK publisher to create a disposable signed container.
#include "container.hpp"

#include <iostream>

namespace
{
    void check(bool result, const char* message)
    {
        if (!result)
            throw std::runtime_error(message);
    }

    template<class Read>
    void rejects(Read read, const char* message)
    {
        try { read(); }
        catch (const std::runtime_error&) { return; }
        throw std::runtime_error(message);
    }

    std::string readStream(const Files::IStreamPtr& stream)
    {
        return {std::istreambuf_iterator<char>(*stream), std::istreambuf_iterator<char>()};
    }
}

int main(int argc, char** argv)
try
{
    check(argc == 2, "Pass an empty directory for the signed fixture");
    const auto root = app::fs::absolute(argv[1]);
    check(!app::fs::exists(root), "Fixture directory already exists");
    const auto data = root / "game/Data Files";
    app::fs::create_directories(data / "meshes");
    std::string pattern(app::packChunk * 2 + 19, ' ');
    for (std::size_t i = 0; i != pattern.size(); ++i)
        pattern[i] = static_cast<char>(i % 251);
    app::write(root / "game/Game.exe", app::bytes("stand-in game fixture"));
    app::write(data / "Morrowind.esm", app::bytes(pattern));
    app::write(data / "meshes/fixture.nif", app::bytes(pattern));
    app::write(data / "morrowind.cel", app::bytes("Cell\tLocalized cell\n"));
    {
        Bsa::BSAFile archive;
        archive.open((data / "Morrowind.bsa").string());
        std::istringstream payload("BSA asset");
        archive.addFile("meshes/bsa.nif", payload);
    }

    const auto project = app::newProject("https://updates.invalid/latest.json", "Game.exe");
    auto binding = app::bootOf(project, 1);
    binding["container"] = "BTWPCK03";
    auto sources = app::scan(root / "game");
    const auto release = app::encryptedRelease(project, 1, "1.0", sources);
    const auto image = root / "BTW.btw";
    const auto launcher = root / "BTW.exe";
    app::packEncrypted(image, binding, app::envelope(release, project.at("privateKey")), sources,
        [](const auto&) {});
    app::writeBindingBytes(app::bytes("SDK-only launcher fixture"), launcher, binding);

    const auto bytesBefore = btw::sha256File(image);
    rejects([&] { Files::mountBtwContent(image.string(), (root / "game/Game.exe").string()); },
        "Unbound launcher was accepted");
    const auto truncated = root / "truncated.btw";
    app::fs::copy_file(image, truncated);
    app::fs::resize_file(truncated, 64);
    rejects([&] { Files::mountBtwContent(truncated.string(), launcher.string()); },
        "Truncated container was accepted");
    Files::mountBtwContent(image.string(), launcher.string());
    const Files::Collections files({Files::BtwDataDirectory}, true);
    const std::string esm = files.getCollection(".esm").getPath("Morrowind.esm").string();
    check(files.doesExist("Morrowind.bsa"), "Packed BSA is not in the file index");
    check(!files.doesExist("Game.exe"), "Launcher or DLL space leaked into Data Files");
    check(files.getCollection(".cel").doesExist("morrowind.cel"), "Packed translations not found");
    check(readStream(Files::openConstrainedFileStream(esm.c_str())) == pattern, "ESM stream differs");
    check(Utils::crc32Checksum(esm) == Utils::crc32Checksum((data / "Morrowind.esm").string()),
        "TES3MP sees a different plugin CRC");

    VFS::Manager vfs(false);
    VFS::registerArchives(&vfs, files, {"Morrowind.bsa"}, true);
    check(readStream(vfs.get("MESHES/bsa.nif")) == "BSA asset", "Packed BSA member differs");
    check(readStream(vfs.get("meshes/fixture.nif")) == pattern, "Packed loose VFS resource differs");
    const auto start = app::packChunk - 17;
    auto range = Files::openConstrainedFileStream(esm.c_str(), start, 32);
    range->seekg(-9, std::ios::end);
    check(readStream(range) == pattern.substr(start + 23, 9), "Seek across a container chunk differs");
    range->clear();
    range->seekg(33);
    check(range->fail(), "Seek escaped the constrained stream");
    rejects([&] { Files::openConstrainedFileStream(esm.c_str(), start, pattern.size()); },
        "Invalid range was accepted");
    check(btw::sha256File(image) == bytesBefore, "Read-only mount changed the container");
    std::cout << "PASS signed BTWPCK03 mount, CRC, VFS, BSA, seek and read-only checks\n";
    return 0;
}
catch (const std::exception& error)
{
    std::cerr << error.what() << '\n';
    return 1;
}
