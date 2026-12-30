// Built by run-integration.ps1 against the same objects as the Windows game.
#define SDL_MAIN_HANDLED 1
#include "Game.h"
#include "Config.h"
#include "ShopSystem.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <share.h>

namespace fs = std::filesystem;
static int failures = 0;
static int tests = 0;
static bool rejectUpload = false;
static int rejected = 0;
static const char* snapshot = nullptr;
static void check(bool ok, const char* label) {
    ++tests;
    if (!ok) ++failures;
    std::cout << (ok ? "PASS " : "FAIL ") << label << std::endl;
}

extern "C" bool __real_SDL_UpdateTexture(SDL_Texture*, const SDL_Rect*, const void*, int);
extern "C" bool __wrap_SDL_UpdateTexture(SDL_Texture* texture, const SDL_Rect* rect, const void* pixels, int pitch) {
    if (rejectUpload) { ++rejected; return false; }
    return __real_SDL_UpdateTexture(texture, rect, pixels, pitch);
}
extern "C" bool __real_SDL_RenderPresent(SDL_Renderer*);
extern "C" bool __wrap_SDL_RenderPresent(SDL_Renderer* renderer) {
    if (snapshot) {
        SDL_Surface* frame = SDL_RenderReadPixels(renderer, nullptr);
        check(frame && frame->w == 1280 && frame->h == 800 && SDL_SavePNG(frame, snapshot), snapshot);
        SDL_DestroySurface(frame);
        snapshot = nullptr;
    }
    return __real_SDL_RenderPresent(renderer);
}

static void checkWaves(const Map& map) {
    WaveManager w;
    bool valid = true;
    std::vector<int> bosses;
    for (int wave = 1; wave <= 10; ++wave) {
        const auto preview = w.previewNextWave();
        if (!w.startNextWave()) { valid = false; break; }
        std::vector<Enemy> spawned;
        for (int i=0; i<128 && w.isSpawning(); ++i) w.update(1.0f, spawned, map.route());
        valid &= !w.isSpawning() && w.currentWave() == wave && int(spawned.size()) == preview.enemyCount;
        for (const auto& enemy: spawned) if (enemy.isBoss()) bosses.push_back(wave);
    }
    check(valid && !w.startNextWave(), "wave previews match spawns and normal mode stops at ten");
    check(bosses == std::vector<int>{5,10}, "one boss each at waves 5 and 10");
    WaveManager tutorial;
    tutorial.setTutorialMode(true);
    tutorial.setWave(3);
    check(!tutorial.startNextWave() && !tutorial.isBossWave(3), "tutorial ends after three waves");
}

static void checkShop() {
    auto& c = Config::instance();
    using Status = ShopActionResult::Status;
    const auto first = ShopSkinId::FireCharmander;
    const auto second = ShopSkinId::FireCharmanderOfficial;
    const int price = shopSkinPrice(first);
    c.setMetaCoins(price - 1);
    auto buy = [&](ShopSkinId id) { return ShopSystem::purchaseOrToggleSkin(c, id).status; };
    check(buy(first)==Status::NotEnoughCoins && c.metaCoins()==price-1 && !c.skinOwned(first),
          "shop refuses an insufficient balance without charging");
    c.setMetaCoins(price);
    check(buy(first)==Status::Purchased && c.skinEquipped(first) && c.metaCoins()==0,
          "exact balance buys and equips one skin");
    c.setMetaCoins(shopSkinPrice(second));
    check(buy(second)==Status::Purchased && !c.skinEquipped(first) && c.skinEquipped(second),
          "new purchase unequips the previous skin in the same family");
    check(buy(first)==Status::Equipped && !c.skinEquipped(second) && c.metaCoins()==0,
          "switching owned skins is free");
}

static void checkDash(Game& g, float step) {
    g.enemies.clear();
    g.enemies.emplace_back(Element::Fire, 1, g.map.route());
    auto& target = g.enemies.front();
    g.agateRush = AgateRush{};
    g.agateRush.phase = AgateRushPhase::Rushing;
    g.agateRush.routeDistance = 58.0f;
    g.updateAgateRush(step);
    const float hp = target.hp();
    g.updateAgateRush(step);
    check(hp < target.maxHp() && target.hp() == hp && g.agateRush.hitEnemyIds.size()==1,
          step < 0.02f ? "one hit at 60 Hz" : "one hit at 20 Hz");
    g.agateRush = AgateRush{};
    g.enemies.clear();
}

static void clickSave(Game& game) {
    // Locate the actual ImGui popup after it has auto-sized.
    game.render();
    game.render();
    auto* popup = ImGui::FindWindowByName("Wave Complete");
    if (!popup || !popup->Active) throw std::runtime_error("missing wave dialog");
    auto& io = ImGui::GetIO();
    const auto x = popup->Pos.x + 28.f + 140.f + 8.f + 70.f;
    const auto y = popup->Pos.y + popup->Size.y - 22.f - 18.f;
    io.AddMousePosEvent(x,y);
    game.render();
    io.AddMouseButtonEvent(0,true);
    game.render();
    io.AddMouseButtonEvent(0,false);
    game.render();
}

static void checkSave(Game& g, bool mouse) {
    g.startNewGame();
    g.startEndlessMode();
    g.selectedBuild = TowerKind::Fire;
    g.buildTower({1,3});
    if (g.towers.empty()) throw std::runtime_error("test placement failed");
    g.towers.front()->upgrade();
    g.waves.setWave(5);
    g.screenState = ScreenState::Paused;
    g.showWaveExitPopup = true;
    const int money = g.player.money;
    const char* path = "endless_save.json";
    std::ofstream(path) << R"({"wave":2,"towers":[]})";
    // No write or delete sharing. A correct implementation must also survive
    // a failure at the last step, when replacing a previous valid save.
    FILE* lock = _fsopen(path,"rb",_SH_DENYWR);
    if (!lock) throw std::runtime_error("could not protect test save");
    auto save = [&] {
        if (mouse) clickSave(g);
        else g.handleKeyDown(SDLK_X);
    };
    save();
    std::fclose(lock);
    std::string old;
    std::getline(std::ifstream(path),old);
    bool held = g.screenState == ScreenState::Paused && g.showWaveExitPopup &&
        g.towers.size()==1 && g.player.money==money && old==R"({"wave":2,"towers":[]})" &&
        std::string(g.message).find("SAVE FAILED")!=std::string::npos;
    check(held, mouse ? "button failure preserves file and dialog" : "X failure preserves file and dialog");
    if (g.screenState != ScreenState::Paused || !g.showWaveExitPopup) return;
    save();
    check(g.screenState==ScreenState::Menu && !g.showWaveExitPopup && g.hasEndlessSave(),
          mouse ? "button retry saves and exits" : "X retry saves and exits");
    g.render();
    g.resumeEndlessFromSave();
    check(g.isEndlessMode && g.waves.currentWave()==5 && g.player.money==money &&
          g.towers.size()==1 && g.towers.front()->level()==2,
          mouse ? "button save restores wave, money and upgraded tower" : "X save restores wave, money and upgraded tower");
    g.returnToMenu();
    g.render();
}

int main(int argc, char** argv) {
    // Never use the player's directory, even if someone launches this by hand.
    auto sandbox = fs::path("check-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(sandbox)) return 2;
    fs::current_path(sandbox);
    std::cout << "Test folder: " << sandbox << std::endl;
    if (argc==2 && std::string(argv[1])=="route") {
        fs::create_directories("assets/data");
        std::ofstream("assets/data/map_config.json") << R"([
            {"id":"Meadow","route":[[1,1],[3,2]]},
            {"id":"Riverbend","route":[[0,0],null,[1,0]]},
            {"id":"Ruins","route":[[1,1],[1,1]]}
        ])";
        Map m;
        for (auto id : {MapId::Meadow, MapId::Riverbend, MapId::Ruins}) {
            m.load(id);
            check(m.route().size()==8 && m.route().front().x < m.left(),mapName(id));
        }
        return failures ? 1 : 0;
    }
    Game game;
    if (!game.initialize()) { std::cerr << SDL_GetError(); std::exit(2); }
    game.render();
    game.handleKeyDown(SDLK_O);
    snapshot = "shop.png";
    game.render();
    checkShop();
    game.returnToMenu();
    game.handleKeyDown(SDLK_RETURN);
    checkWaves(game.map);
    int starting = game.player.money;
    // The factory rejects unsupported kinds. No real UI choice uses this value.
    game.selectedBuild = static_cast<TowerKind>(99);
    game.buildTower({1,3});
    check(game.towers.empty() && game.player.money==starting, "factory rejection keeps balance");
    game.player.money = starting;
    game.handleKeyDown(SDLK_1);
    game.handleMouseDown(130,330,SDL_BUTTON_LEFT);
    game.handleKeyDown(SDLK_2);
    game.handleMouseDown(250,450,SDL_BUTTON_LEFT);
    check(game.towers.size()==2 && game.player.money==starting-towerInfo(TowerKind::Fire).cost-towerInfo(TowerKind::Water).cost,
          "fire and water placement debits exactly two purchases");
    game.handleKeyDown(SDLK_N);
    for (int t=0; t<240; ++t) game.update(1.0f/60.0f);
    check(game.waves.currentWave()==1 && !game.enemies.empty(),"first wave reaches the battlefield");
    snapshot="battle.png";
    game.render();
    checkDash(game,1.0f/60.0f);
    checkDash(game,0.05f);
    rejectUpload=true;
    SDL_Texture* tex = game.renderer->loadTexture("../assets/images/ui/title_logo.png");
    rejectUpload=false;
    check(rejected==1 && !tex,"failed pixel upload discards the texture");
    if (tex) game.renderer->destroyTexture(tex);
    checkSave(game,false);
    checkSave(game,true);
    std::cout << "Integration checks: " << tests-failures << "/" << tests << std::endl;
    return failures ? 1 : 0;
}
