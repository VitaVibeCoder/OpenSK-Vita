// Mods: with a plugin listed in OSKC_PLUGINS, loose meshes and textures count, and only then.
#include "bsa.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>

#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

#ifdef _WIN32
static int setenv(const char *k, const char *v, int) { return _putenv_s(k, v); }
static int unsetenv(const char *k) { return _putenv_s(k, ""); }
#endif

namespace fs = std::filesystem;

int main() {
    const fs::path d = fs::temp_directory_path() / "osk_modfiles_test";
    fs::remove_all(d);
    fs::create_directories(d / "Meshes" / "Actors");
    // a minimal plugin: a TES4 record without subrecords
    char tes4[24] = {'T', 'E', 'S', '4'};
    for (const char *n : {"Skyrim.esm", "Bijin AIO.esp"}) std::ofstream(d / n, std::ios::binary).write(tes4, sizeof tes4);
    std::ofstream(d / "Meshes" / "Actors" / "Head.NIF") << "head";
    const std::string dir = d.string(), want = "meshes/actors/head.nif";
    std::vector<u8> got;

    unsetenv("OSKC_PLUGINS");
    CHECK(!oska::mods_listed(dir) && oska::mod_loose_files(dir).empty());
    {
        oska::BsaSet s;
        std::string err;
        CHECK(s.open_data_dir(dir, {}, &err) && !s.find(want));
    }
    setenv("OSKC_PLUGINS", "Skyrim.esm,Bijin AIO.esp", 1);
    CHECK(oska::mods_listed(dir));
    CHECK(oska::mod_loose_files(dir).size() == 1 && oska::mod_loose_files(dir)[0] == want);
    {
        oska::BsaSet s;
        std::string err;
        CHECK(s.open_data_dir(dir, {}, &err));
        CHECK(s.extract("Meshes\\Actors\\head.nif", got, &err) && got.size() == 4 && !std::memcmp(got.data(), "head", 4));
    }
    fs::remove_all(d);
    std::printf("ok\n");
    return 0;
}
