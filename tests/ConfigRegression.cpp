#include "Config.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <chrono>
#include <stdexcept>
int main() {
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() / ("td-check-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(dir)) return 2;
    const auto path = dir / "profile.json";
    auto& c = Config::instance();
    auto load = [&](const char* data) {
        std::ofstream out(path);
        out << data;
        out.close();
        if (!out) throw std::runtime_error("cannot prepare test file");
        c.load(path.string());
    };
    int failures = 0;
    auto check = [&](bool ok, const char* name) {
        std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
        if (!ok) ++failures;
    };
    c.load(path.string());
    check(fs::is_regular_file(path), "missing file creates default profile");
    auto reset = [&] {
        load(R"({"audio":{"music_volume":0.25},"game":{"fullscreen":false},"shop":{"coins":80}})");
    };
    reset();
    check(c.musicVolume()==0.25f && c.metaCoins()==80 && !c.fullscreen(), "valid profile");
    load(R"({"audio":{"music_volume":0.75},"game":{"fullscreen":true},"shop":{"coins":"oops"}})");
    std::cout << "volume=" << c.musicVolume() << " fullscreen=" << c.fullscreen() << " coins=" << c.metaCoins() << '\n';
    check(c.musicVolume()==0.25f && !c.fullscreen() && c.metaCoins()==80, "reject partial update");
    reset();
    load(R"({"game":{"fullscreen":true},"shop":{"coins":4294967296}})");
    check(!c.fullscreen() && c.metaCoins()==80, "reject overflowing balance");
    reset();
    load(R"({"audio":{"music_volume":0.75},"shop":{"coins":0.5}})");
    check(c.musicVolume()==0.25f && c.metaCoins()==80, "reject fractional balance");
    reset();
    load(R"({"audio":{"muted":true},"shop":{"owned_skins":[]}})");
    check(!c.isMuted(), "reject invalid skin section");
    reset();
    load(R"({"audio":{"music_volume":5,"sound_volume":-2},"shop":{"coins":-4}})");
    check(c.musicVolume()==1 && c.soundVolume()==0 && c.metaCoins()==0, "clamp valid numeric inputs");
    load(R"({"shop":{"coins":12}})");
    check(c.musicVolume()==1 && c.metaCoins()==12, "missing fields keep prior values");
    load("{");
    check(c.musicVolume()==1 && c.metaCoins()==12, "malformed JSON keeps prior state");
    c.save(path.string());
    c.setMetaCoins(0);
    c.load(path.string());
    check(c.metaCoins()==12, "save and reload");
    fs::remove(path);
    fs::remove(dir);
    return failures ? 1 : 0;
}
