#include "audio.hpp"
#include "levels.hpp"
#include "physics.hpp"
#include "renderer.hpp"
#include "save.hpp"
#include "skins.hpp"
#include "types.hpp"

#include <SDL3/SDL.h>
#include <cairo/cairo.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

bool simulateAiClearLevel(int levelNum, sh::SaveData& save, float* outTime = nullptr) {
    using namespace sh;
    GameWorld world;
    world.startLevel(levelNum);

    // Generous step budget for 30-45s levels (80 seconds max simulated time)
    int maxSteps = 120 * 80;
    for (int step = 0; step < maxSteps; ++step) {
        if (world.screen() == UiScreen::LevelComplete) {
            if (outTime) *outTime = world.levelTime();
            return true;
        }
        if (world.screen() == UiScreen::Failed) {
            std::cerr << "  [TRACE] Lv " << levelNum << " failed at step=" << step
                      << " pos=(" << world.player().pos.x << "," << world.player().pos.y << ")"
                      << " vel=(" << world.player().vel.x << "," << world.player().vel.y << ")"
                      << " finishX=" << world.level().finishX << "\n";
            return false;
        }

        if (!world.player().hooked) {
            int best = world.findBestHook();
            if (best != -1) {
                const Vec2& hp = world.level().hooks[best].pos;
                float dx = hp.x - world.player().pos.x;
                float dy = hp.y - world.player().pos.y;
                // Human-like grapple: grab ahead when level/falling, or grab any reachable hook to save a low fall
                if ((dx > -35.0f && dx < 320.0f && world.player().vel.y > -240.0f && dy < 220.0f) ||
                    (world.player().pos.y > 140.0f && dx > -280.0f)) {
                    world.setInputHeld(true, nullptr);
                }
            }
        } else {
            const Vec2& hp = world.level().hooks[world.player().hookIndex].pos;
            Vec2 r = world.player().pos - hp;
            // Release on the forward upswing, or when swinging strongly forward below a closer next hook
            int nextBest = world.findBestHook();
            bool betterAhead = (nextBest != -1 && nextBest != world.player().hookIndex &&
                                world.level().hooks[nextBest].pos.x > hp.x + 80.0f &&
                                r.x > 10.0f && world.player().vel.x > 180.0f && world.player().vel.y < 40.0f);
            // Don't release if no hook is ahead and finishX is still far away
            bool hasHookOrFinishAhead = (world.player().pos.x + 360.0f >= world.level().finishX) ||
                                        (nextBest != -1 && nextBest != world.player().hookIndex);
            if (hasHookOrFinishAhead && ((r.x > 35.0f && world.player().vel.y < -40.0f && world.player().vel.x > 180.0f) || betterAhead)) {
                world.setInputHeld(false, nullptr);
            }
        }
        world.stepFixed(FIXED_DT, nullptr, &save);
    }
    std::cerr << "  [TRACE] Lv " << levelNum << " timed out at pos=("
              << world.player().pos.x << "," << world.player().pos.y << ") hooked="
              << world.player().hooked << " finishX=" << world.level().finishX << "\n";
    return false;
}

int runHeadlessTests() {
    using namespace sh;
    std::cout << "Running Stickman Hook infinite-level & skin-maker headless suite...\n";

    // 1. Validate geometric invariants across Levels 1..200 + 300, 500, 1000
    std::vector<int> geomLevels;
    for (int i = 1; i <= 200; ++i) geomLevels.push_back(i);
    geomLevels.push_back(300);
    geomLevels.push_back(500);
    geomLevels.push_back(1000);

    for (int i : geomLevels) {
        LevelDef lvl = buildLevel(i);
        if (lvl.number != i || lvl.hooks.size() < 80 || lvl.pads.empty()) {
            std::cerr << "FAIL: Level " << i << " too short or missing starter pad (hooks=" << lvl.hooks.size() << ")\n";
            return 1;
        }
        if (lvl.finishX <= lvl.hooks.back().basePos.x) {
            std::cerr << "FAIL: Level " << i << " finishX behind last hook\n";
            return 1;
        }
        float firstDist = (lvl.hooks[0].basePos - lvl.spawnPos).len();
        if (firstDist > MAX_HOOK_RANGE) {
            std::cerr << "FAIL: Level " << i << " first hook too far: " << firstDist << "\n";
            return 1;
        }
        for (size_t h = 1; h < lvl.hooks.size(); ++h) {
            float d = (lvl.hooks[h].basePos - lvl.hooks[h - 1].basePos).len();
            if (d > MAX_HOOK_RANGE * 0.96f) {
                std::cerr << "FAIL: Level " << i << " base hook gap too large: " << d << "\n";
                return 1;
            }
        }
    }

    // Verify difficulty & hook-count progression
    float d16 = getLevelDifficulty(16);
    float d50 = getLevelDifficulty(50);
    float d150 = getLevelDifficulty(150);
    if (!(d16 < d50 && d50 < d150)) {
        std::cerr << "FAIL: Difficulty curve not monotonically escalating\n";
        return 1;
    }
    if (buildLevel(150).hooks.size() <= buildLevel(16).hooks.size()) {
        std::cerr << "FAIL: High-level hook count did not scale up\n";
        return 1;
    }
    std::cout << "  [OK] Infinite level geometry (1..200, 300, 500, 1000) & difficulty curve verified\n";

    // 2. Test starter bouncy pad + Space/Click grapple + pendulum swing + release pop
    GameWorld world;
    world.startLevel(1);
    SaveData save;

    bool bouncedUp = false;
    for (int i = 0; i < 180; ++i) {
        world.stepFixed(FIXED_DT, nullptr, &save);
        if (world.player().vel.y < -600.0f) {
            bouncedUp = true;
            break;
        }
    }
    if (!bouncedUp) {
        std::cerr << "FAIL: Player did not bounce upward off starter pad\n";
        return 1;
    }

    world.setInputHeld(true, nullptr);
    if (!world.player().hooked) {
        std::cerr << "FAIL: Player failed to attach to hook when Space/Click pressed\n";
        return 1;
    }

    float startX = world.player().pos.x;
    for (int i = 0; i < 144; ++i) {
        world.stepFixed(FIXED_DT, nullptr, &save);
        if (world.player().hooked) {
            Vec2 hp = world.level().hooks[world.player().hookIndex].pos;
            float d = (world.player().pos - hp).len();
            if (d > world.player().ropeLen + 1.5f) {
                std::cerr << "FAIL: Rope length constraint violated\n";
                return 1;
            }
        }
    }
    if (world.player().pos.x <= startX + 120.0f || world.player().morph < 0.8f) {
        std::cerr << "FAIL: Swing did not build forward momentum or morph stickman\n";
        return 1;
    }

    world.setInputHeld(false, nullptr);
    for (int i = 0; i < 30; ++i) {
        world.stepFixed(FIXED_DT, nullptr, &save);
    }
    if (world.player().hooked || world.player().morph > 0.3f) {
        std::cerr << "FAIL: Release did not unhook or morph back toward ball\n";
        return 1;
    }
    std::cout << "  [OK] Bouncy pad, Space/Click grapple, tether, swing pump, and release verified\n";

    // 3. Full physics solvability & ~30s duration sweep: Levels 1..30 + 40, 50, 75, 100, 150, 250, 500, 1000
    std::vector<int> playtestLevels;
    for (int i = 1; i <= 30; ++i) playtestLevels.push_back(i);
    playtestLevels.push_back(40);
    playtestLevels.push_back(50);
    playtestLevels.push_back(75);
    playtestLevels.push_back(100);
    playtestLevels.push_back(150);
    playtestLevels.push_back(250);
    playtestLevels.push_back(500);
    playtestLevels.push_back(1000);

    float minTime = 1e9f;
    float maxTime = 0.0f;
    double sumTime = 0.0;
    for (int lvl : playtestLevels) {
        float t = 0.0f;
        if (!simulateAiClearLevel(lvl, save, &t)) {
            std::cerr << "FAIL: Physics AI could not complete Level " << lvl << "\n";
            return 1;
        }
        minTime = std::min(minTime, t);
        maxTime = std::max(maxTime, t);
        sumTime += t;
        if (lvl == 1 || lvl == 15 || lvl == 50 || lvl == 100 || lvl == 1000) {
            std::cout << "    Level " << lvl << " (" << buildLevel(lvl).hooks.size()
                      << " hooks) cleared in " << t << "s\n";
        }
    }
    double avgTime = sumTime / static_cast<double>(playtestLevels.size());
    if (avgTime < 24.0 || minTime < 20.0f) {
        std::cerr << "FAIL: Levels still too short (min=" << minTime << "s, avg=" << avgTime << "s)\n";
        return 1;
    }
    if (save.highestUnlocked < 1001) {
        std::cerr << "FAIL: Unbounded progression did not advance past 1000\n";
        return 1;
    }
    std::cout << "  [OK] Physics cleared Levels 1..30 + 40,50,75,100,150,250,500,1000 (avg="
              << avgTime << "s, min=" << minTime << "s, max=" << maxTime << "s)\n";

    // 4. Death plane check
    world.startLevel(2);
    world.playerMut().pos = {300.0f, world.level().deathY + 20.0f};
    world.stepFixed(FIXED_DT, nullptr, &save);
    if (world.screen() != UiScreen::Failed) {
        std::cerr << "FAIL: Falling below deathY did not trigger Failed screen\n";
        return 1;
    }
    std::cout << "  [OK] Death plane failure state verified\n";

    // 5. Endless mode check
    world.startEndless(99u);
    size_t initialHooks = world.level().hooks.size();
    world.playerMut().pos.x = 3200.0f;
    world.stepFixed(FIXED_DT, nullptr, &save);
    if (world.level().hooks.size() <= initialHooks) {
        std::cerr << "FAIL: Endless mode did not generate new hooks ahead\n";
        return 1;
    }
    std::cout << "  [OK] Endless procedural generation verified\n";

    // 6. Save/Load roundtrip with infinite level times & custom skins
    std::string tmpSave = "/tmp/stickman_hook_test_save.cfg";
    save.currentLevel = 142;
    save.highestUnlocked = 150;
    save.endlessBestMeters = 850;
    save.muted = true;
    save.bestTimes[1000] = 14.32f;

    CustomSkinData cs;
    cs.name = "Neon Ninja";
    cs.bodyColor = Color::fromHex(0x112233);
    cs.accentColor = Color::fromHex(0x44FFAA);
    cs.trailColor = Color::fromHex(0xFF00CC);
    cs.eyeColor = Color::fromHex(0xEEEEEE);
    cs.eyeStyle = EyeStyle::Shades;
    cs.hatStyle = HatStyle::DevilHorns;
    cs.patternStyle = PatternStyle::Stripes;
    cs.rainbowTrail = true;

    save.customSkins.clear();
    save.customSkins.push_back(cs);
    save.selectedSkin = NUM_BUILTIN_SKINS; // Custom slot 0

    if (!writeSaveData(save, tmpSave)) {
        std::cerr << "FAIL: writeSaveData failed\n";
        return 1;
    }
    SaveData loaded = loadSaveData(tmpSave);
    std::error_code ec;
    fs::remove(tmpSave, ec);

    if (loaded.currentLevel != 142 || loaded.highestUnlocked != 150 ||
        loaded.selectedSkin != NUM_BUILTIN_SKINS || loaded.customSkins.size() != 1 ||
        loaded.bestTimes.find(1000) == loaded.bestTimes.end() ||
        std::abs(loaded.bestTimes[1000] - 14.32f) > 0.01f) {
        std::cerr << "FAIL: Infinite Save/Load roundtrip mismatch\n";
        return 1;
    }
    const CustomSkinData& rcs = loaded.customSkins[0];
    if (rcs.name != "Neon Ninja" || rcs.eyeStyle != EyeStyle::Shades ||
        rcs.hatStyle != HatStyle::DevilHorns || rcs.patternStyle != PatternStyle::Stripes ||
        !rcs.rainbowTrail || getActiveSkin(loaded).name != "Neon Ninja") {
        std::cerr << "FAIL: Custom skin fields did not roundtrip cleanly\n";
        return 1;
    }
    std::cout << "  [OK] Infinite save & custom skin maker roundtrip verified\n";

    std::cout << "ALL HEADLESS TESTS PASSED\n";
    return 0;
}

int renderPreviewScreenshots(const std::string& outDir) {
    using namespace sh;
    fs::create_directories(outDir);

    const int W = 1280;
    const int H = 720;
    SaveData save;
    save.currentLevel = 42;
    save.highestUnlocked = 45;
    save.selectedSkin = 1;

    SkinCreatorState creator;
    creator.draft = makeDefaultCustomSkin(0);
    creator.draft.name = "Cyber King";
    creator.draft.bodyColor = Color::fromHex(0x1E90FF);
    creator.draft.accentColor = Color::fromHex(0xFFD32A);
    creator.draft.trailColor = Color::fromHex(0x00D8D6);
    creator.draft.eyeStyle = EyeStyle::Shades;
    creator.draft.hatStyle = HatStyle::Crown;
    creator.draft.patternStyle = PatternStyle::Stripes;
    creator.draft.rainbowTrail = true;
    creator.editingName = true;

    GameRenderer renderer;

    auto writePng = [&](const std::string& filename, const GameWorld& w, int page) {
        cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, W, H);
        cairo_t* cr = cairo_create(surf);
        renderer.render(cr, W, H, w, save, creator, page, -1.0f, -1.0f);
        cairo_surface_flush(surf);
        std::string p = outDir + "/" + filename;
        cairo_status_t st = cairo_surface_write_to_png(surf, p.c_str());
        cairo_destroy(cr);
        cairo_surface_destroy(surf);
        if (st != CAIRO_STATUS_SUCCESS) {
            std::cerr << "Failed writing " << p << "\n";
            return false;
        }
        std::cout << "Wrote " << p << "\n";
        return true;
    };

    // 1. Title screen
    {
        GameWorld world;
        world.startTitleDemo();
        for (int i = 0; i < 160; ++i) world.stepFixed(FIXED_DT, nullptr, &save);
        if (!writePng("preview_title.png", world, 0)) return 1;
    }

    // 2. Gameplay mid-swing (Level 3)
    {
        GameWorld world;
        world.startLevel(3);
        for (int i = 0; i < 65; ++i) world.stepFixed(FIXED_DT, nullptr, &save);
        world.setInputHeld(true, nullptr);
        for (int i = 0; i < 55; ++i) world.stepFixed(FIXED_DT, nullptr, &save);
        world.setInputHeld(false, nullptr);
        for (int i = 0; i < 28; ++i) world.stepFixed(FIXED_DT, nullptr, &save);
        world.setInputHeld(true, nullptr);
        for (int i = 0; i < 26; ++i) world.stepFixed(FIXED_DT, nullptr, &save);
        if (!writePng("preview_gameplay.png", world, 0)) return 1;
    }

    // 3. Skin Creator Studio
    {
        GameWorld world;
        world.startTitleDemo();
        for (int i = 0; i < 90; ++i) world.stepFixed(FIXED_DT, nullptr, &save);
        world.setScreen(UiScreen::SkinCreator);
        if (!writePng("preview_skin_creator.png", world, 0)) return 1;
    }

    // 4. Paginated Infinite Level Select (Page 2: Levels 31-60)
    {
        GameWorld world;
        world.startTitleDemo();
        for (int i = 0; i < 90; ++i) world.stepFixed(FIXED_DT, nullptr, &save);
        world.setScreen(UiScreen::LevelSelect);
        if (!writePng("preview_level_select.png", world, 1)) return 1;
    }

    // 5. Level 100 gameplay preview
    {
        GameWorld world;
        world.startLevel(100);
        for (int i = 0; i < 65; ++i) world.stepFixed(FIXED_DT, nullptr, &save);
        world.setInputHeld(true, nullptr);
        for (int i = 0; i < 38; ++i) world.stepFixed(FIXED_DT, nullptr, &save);
        if (!writePng("preview_level100.png", world, 0)) return 1;
    }

    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--headless-test") {
            return runHeadlessTests();
        }
        if (arg == "--render-preview" && i + 1 < argc) {
            return renderPreviewScreenshots(argv[i + 1]);
        }
    }

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return 1;
    }

    int winW = 1280;
    int winH = 720;
    SDL_Window* window = SDL_CreateWindow("Stickman Hook", winW, winH, SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* sdlRenderer = SDL_CreateRenderer(window, nullptr);
    if (!sdlRenderer) {
        std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderVSync(sdlRenderer, 1);

    SDL_Texture* frameTex = SDL_CreateTexture(sdlRenderer, SDL_PIXELFORMAT_ARGB8888,
                                              SDL_TEXTUREACCESS_STREAMING, winW, winH);
    if (!frameTex) {
        std::cerr << "SDL_CreateTexture failed: " << SDL_GetError() << "\n";
        SDL_DestroyRenderer(sdlRenderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    sh::SaveData save = sh::loadSaveData();
    sh::AudioEngine audio;
    audio.init(save.muted);

    sh::GameWorld world;
    world.startTitleDemo();

    sh::GameRenderer renderer;
    sh::UiScreen modalReturnScreen = sh::UiScreen::Title;
    sh::UiScreen creatorReturnScreen = sh::UiScreen::Skins;
    sh::SkinCreatorState creator;
    int levelSelectPage = std::max(0, (save.currentLevel - 1) / sh::LEVELS_PER_PAGE);
    uint32_t creatorRng = 0x98765432u;
    bool wasEndless = false;

    bool running = true;
    bool spaceHeld = false;
    bool mouseHeld = false;
    float mouseX = -100.0f;
    float mouseY = -100.0f;

    auto setTextEditing = [&](bool enable) {
        if (creator.editingName == enable) return;
        creator.editingName = enable;
        if (enable) SDL_StartTextInput(window);
        else SDL_StopTextInput(window);
    };

    auto getTargetColorPtr = [&]() -> sh::Color* {
        switch (creator.colorTarget) {
            case 0: return &creator.draft.bodyColor;
            case 1: return &creator.draft.accentColor;
            case 2: return &creator.draft.trailColor;
            default: return &creator.draft.eyeColor;
        }
    };

    auto applySliderAt = [&](int channel, float mx) {
        for (const auto& s : renderer.sliders()) {
            if (s.channel == channel && s.w > 1.0f) {
                float t = std::clamp((mx - s.x) / s.w, 0.0f, 1.0f);
                sh::Color* col = getTargetColorPtr();
                if (channel == 0) col->r = t;
                else if (channel == 1) col->g = t;
                else if (channel == 2) col->b = t;
                break;
            }
        }
    };

    auto saveDraftToSlot = [&]() -> int {
        int slot = creator.editingSlot;
        if (slot < 0 || slot >= static_cast<int>(save.customSkins.size())) {
            if (static_cast<int>(save.customSkins.size()) < sh::MAX_CUSTOM_SKINS) {
                slot = static_cast<int>(save.customSkins.size());
                save.customSkins.push_back(creator.draft);
            } else {
                slot = sh::MAX_CUSTOM_SKINS - 1;
                save.customSkins[slot] = creator.draft;
            }
        } else {
            save.customSkins[slot] = creator.draft;
        }
        int skinId = sh::NUM_BUILTIN_SKINS + slot;
        save.selectedSkin = skinId;
        sh::writeSaveData(save);
        return slot;
    };

    auto releaseAllInputs = [&]() {
        spaceHeld = false;
        mouseHeld = false;
        world.setInputHeld(false, &audio);
    };

    auto startCurrentLevel = [&]() {
        setTextEditing(false);
        wasEndless = false;
        releaseAllInputs();
        world.startLevel(save.currentLevel);
    };

    auto startEndlessMode = [&]() {
        setTextEditing(false);
        wasEndless = true;
        releaseAllInputs();
        world.startEndless(static_cast<uint32_t>(SDL_GetTicksNS() & 0xFFFFFFFFu));
    };

    auto restartActive = [&]() {
        setTextEditing(false);
        releaseAllInputs();
        if (wasEndless || world.level().isEndless) {
            startEndlessMode();
        } else {
            world.startLevel(world.level().number > 0 ? world.level().number : save.currentLevel);
        }
    };

    auto handleUiAction = [&](sh::UiAction act, int param) {
        using sh::UiAction;
        using sh::UiScreen;
        audio.playUiClick();

        if (act != UiAction::FocusSkinName) {
            setTextEditing(false);
        }

        switch (act) {
            case UiAction::PlayCurrent:
                startCurrentLevel();
                break;
            case UiAction::PlayEndless:
                startEndlessMode();
                break;
            case UiAction::OpenLevels:
                if (world.screen() != UiScreen::LevelSelect &&
                    world.screen() != UiScreen::Skins &&
                    world.screen() != UiScreen::SkinCreator) {
                    modalReturnScreen = world.screen();
                }
                levelSelectPage = std::max(0, (save.currentLevel - 1) / sh::LEVELS_PER_PAGE);
                releaseAllInputs();
                world.setScreen(UiScreen::LevelSelect);
                break;
            case UiAction::OpenSkins:
                if (world.screen() != UiScreen::LevelSelect &&
                    world.screen() != UiScreen::Skins &&
                    world.screen() != UiScreen::SkinCreator) {
                    modalReturnScreen = world.screen();
                }
                releaseAllInputs();
                world.setScreen(UiScreen::Skins);
                break;
            case UiAction::OpenSkinCreator: {
                if (world.screen() == UiScreen::Title || world.screen() == UiScreen::Skins) {
                    creatorReturnScreen = world.screen();
                } else {
                    modalReturnScreen = world.screen();
                    creatorReturnScreen = UiScreen::Skins;
                }
                creator.editingSlot = -1;
                creator.draft = sh::makeDefaultCustomSkin(static_cast<int>(save.customSkins.size()));
                creator.colorTarget = 0;
                creator.activeSlider = -1;
                releaseAllInputs();
                world.setScreen(UiScreen::SkinCreator);
                break;
            }
            case UiAction::EditCustomSkin: {
                if (param >= 0 && param < static_cast<int>(save.customSkins.size())) {
                    creatorReturnScreen = UiScreen::Skins;
                    creator.editingSlot = param;
                    creator.draft = save.customSkins[param];
                    creator.colorTarget = 0;
                    creator.activeSlider = -1;
                    world.setScreen(UiScreen::SkinCreator);
                }
                break;
            }
            case UiAction::DeleteCustomSkin: {
                if (creator.editingSlot >= 0 && creator.editingSlot < static_cast<int>(save.customSkins.size())) {
                    int removedId = sh::NUM_BUILTIN_SKINS + creator.editingSlot;
                    save.customSkins.erase(save.customSkins.begin() + creator.editingSlot);
                    if (save.selectedSkin == removedId) save.selectedSkin = 0;
                    else if (save.selectedSkin > removedId) save.selectedSkin--;
                    sh::writeSaveData(save);
                }
                creator.editingSlot = -1;
                world.setScreen(UiScreen::Skins);
                break;
            }
            case UiAction::SaveCustomSkin: {
                saveDraftToSlot();
                world.setScreen(creatorReturnScreen);
                break;
            }
            case UiAction::TestCustomSkin: {
                saveDraftToSlot();
                startCurrentLevel();
                break;
            }
            case UiAction::RandomizeCustomSkin:
                creator.draft = sh::makeRandomCustomSkin(creatorRng);
                break;
            case UiAction::SelectColorTarget:
                creator.colorTarget = std::clamp(param, 0, 3);
                break;
            case UiAction::SelectColorSwatch: {
                const auto& sw = sh::getCreatorSwatches();
                if (param >= 0 && param < static_cast<int>(sw.size())) {
                    *getTargetColorPtr() = sh::Color::fromHex(sw[param]);
                }
                break;
            }
            case UiAction::ToggleRainbowTrail:
                creator.draft.rainbowTrail = !creator.draft.rainbowTrail;
                break;
            case UiAction::FocusSkinName:
                setTextEditing(true);
                break;
            case UiAction::CycleEyeStyle: {
                int cnt = static_cast<int>(sh::EyeStyle::Count);
                int v = (static_cast<int>(creator.draft.eyeStyle) + param + cnt) % cnt;
                creator.draft.eyeStyle = static_cast<sh::EyeStyle>(v);
                break;
            }
            case UiAction::CycleHatStyle: {
                int cnt = static_cast<int>(sh::HatStyle::Count);
                int v = (static_cast<int>(creator.draft.hatStyle) + param + cnt) % cnt;
                creator.draft.hatStyle = static_cast<sh::HatStyle>(v);
                break;
            }
            case UiAction::CyclePatternStyle: {
                int cnt = static_cast<int>(sh::PatternStyle::Count);
                int v = (static_cast<int>(creator.draft.patternStyle) + param + cnt) % cnt;
                creator.draft.patternStyle = static_cast<sh::PatternStyle>(v);
                break;
            }
            case UiAction::LevelPagePrev:
                levelSelectPage = std::max(0, levelSelectPage - 1);
                break;
            case UiAction::LevelPageNext:
                ++levelSelectPage;
                break;
            case UiAction::UnlockMoreLevels: {
                int pageMax = (levelSelectPage + 1) * sh::LEVELS_PER_PAGE;
                save.highestUnlocked = std::max(save.highestUnlocked + sh::LEVELS_PER_PAGE, pageMax);
                sh::writeSaveData(save);
                break;
            }
            case UiAction::Resume:
                world.setScreen(UiScreen::Playing);
                break;
            case UiAction::Restart:
                restartActive();
                break;
            case UiAction::NextLevel:
                releaseAllInputs();
                save.currentLevel = world.level().number + 1;
                sh::writeSaveData(save);
                startCurrentLevel();
                break;
            case UiAction::MainMenu:
                releaseAllInputs();
                world.startTitleDemo();
                break;
            case UiAction::ToggleMute:
                save.muted = !save.muted;
                audio.setMuted(save.muted);
                sh::writeSaveData(save);
                break;
            case UiAction::PauseGame:
                releaseAllInputs();
                world.setScreen(UiScreen::Paused);
                break;
            case UiAction::CloseModal:
                if (world.screen() == UiScreen::SkinCreator) {
                    world.setScreen(creatorReturnScreen);
                } else {
                    world.setScreen(modalReturnScreen);
                }
                break;
            case UiAction::SelectLevel:
                save.currentLevel = std::max(1, param);
                sh::writeSaveData(save);
                startCurrentLevel();
                break;
            case UiAction::SelectSkin:
                if (sh::isSkinUnlocked(save, param)) {
                    save.selectedSkin = param;
                    sh::writeSaveData(save);
                }
                break;
            case UiAction::None:
                break;
        }
    };

    Uint64 prevNS = SDL_GetTicksNS();

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (ev.type == SDL_EVENT_WINDOW_RESIZED) {
                int nw = std::max(320, ev.window.data1);
                int nh = std::max(240, ev.window.data2);
                if (nw != winW || nh != winH) {
                    winW = nw;
                    winH = nh;
                    SDL_DestroyTexture(frameTex);
                    frameTex = SDL_CreateTexture(sdlRenderer, SDL_PIXELFORMAT_ARGB8888,
                                                 SDL_TEXTUREACCESS_STREAMING, winW, winH);
                }
            } else if (ev.type == SDL_EVENT_MOUSE_MOTION) {
                mouseX = ev.motion.x;
                mouseY = ev.motion.y;
                if (world.screen() == sh::UiScreen::SkinCreator && creator.activeSlider >= 0) {
                    applySliderAt(creator.activeSlider, mouseX);
                }
            } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                mouseX = ev.button.x;
                mouseY = ev.button.y;
                if (ev.button.button == SDL_BUTTON_LEFT) {
                    if (world.screen() == sh::UiScreen::SkinCreator) {
                        int sl = renderer.hitTestSlider(mouseX, mouseY);
                        if (sl >= 0) {
                            setTextEditing(false);
                            creator.activeSlider = sl;
                            applySliderAt(sl, mouseX);
                            continue;
                        }
                    }

                    sh::UiAction act = sh::UiAction::None;
                    int param = 0;
                    if (renderer.hitTest(mouseX, mouseY, act, param)) {
                        handleUiAction(act, param);
                    } else {
                        setTextEditing(false);
                        if (world.screen() == sh::UiScreen::Playing) {
                            mouseHeld = true;
                            world.setInputHeld(true, &audio);
                        } else if (world.screen() == sh::UiScreen::Failed && world.resultCooldown() <= 0.0f) {
                            restartActive();
                        } else if (world.screen() == sh::UiScreen::LevelComplete && world.resultCooldown() <= 0.0f) {
                            handleUiAction(sh::UiAction::NextLevel, 0);
                        }
                    }
                }
            } else if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                if (ev.button.button == SDL_BUTTON_LEFT) {
                    creator.activeSlider = -1;
                    mouseHeld = false;
                    if (!spaceHeld) {
                        world.setInputHeld(false, &audio);
                    }
                }
            } else if (ev.type == SDL_EVENT_TEXT_INPUT) {
                if (world.screen() == sh::UiScreen::SkinCreator && creator.editingName && ev.text.text) {
                    for (const char* p = ev.text.text; *p != '\0'; ++p) {
                        char ch = *p;
                        if (ch >= 32 && ch < 127 && ch != '=' && creator.draft.name.size() < 16) {
                            creator.draft.name.push_back(ch);
                        }
                    }
                }
            } else if (ev.type == SDL_EVENT_KEY_DOWN) {
                SDL_Keycode key = ev.key.key;

                // Handle text box editing keys first
                if (world.screen() == sh::UiScreen::SkinCreator && creator.editingName) {
                    if (key == SDLK_BACKSPACE) {
                        if (!creator.draft.name.empty()) creator.draft.name.pop_back();
                    } else if (key == SDLK_RETURN || key == SDLK_RETURN2 || key == SDLK_ESCAPE) {
                        setTextEditing(false);
                    }
                    continue;
                }

                if (ev.key.repeat) continue;
                if (key == SDLK_SPACE) {
                    if (world.screen() == sh::UiScreen::Playing) {
                        spaceHeld = true;
                        world.setInputHeld(true, &audio);
                    } else if (world.screen() == sh::UiScreen::Title) {
                        startCurrentLevel();
                    } else if (world.screen() == sh::UiScreen::Failed && world.resultCooldown() <= 0.0f) {
                        restartActive();
                    } else if (world.screen() == sh::UiScreen::LevelComplete && world.resultCooldown() <= 0.0f) {
                        handleUiAction(sh::UiAction::NextLevel, 0);
                    } else if (world.screen() == sh::UiScreen::Paused) {
                        world.setScreen(sh::UiScreen::Playing);
                    }
                } else if (key == SDLK_R) {
                    if (world.screen() == sh::UiScreen::Playing ||
                        world.screen() == sh::UiScreen::Paused ||
                        world.screen() == sh::UiScreen::Failed ||
                        world.screen() == sh::UiScreen::LevelComplete) {
                        restartActive();
                    }
                } else if (key == SDLK_ESCAPE || key == SDLK_P) {
                    if (world.screen() == sh::UiScreen::Playing) {
                        releaseAllInputs();
                        world.setScreen(sh::UiScreen::Paused);
                    } else if (world.screen() == sh::UiScreen::Paused) {
                        world.setScreen(sh::UiScreen::Playing);
                    } else if (world.screen() == sh::UiScreen::LevelSelect ||
                               world.screen() == sh::UiScreen::Skins) {
                        world.setScreen(modalReturnScreen);
                    } else if (world.screen() == sh::UiScreen::SkinCreator) {
                        world.setScreen(creatorReturnScreen);
                    }
                } else if (key == SDLK_M) {
                    save.muted = !save.muted;
                    audio.setMuted(save.muted);
                    sh::writeSaveData(save);
                } else if (key == SDLK_F11) {
                    bool isFs = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
                    SDL_SetWindowFullscreen(window, !isFs);
                }
            } else if (ev.type == SDL_EVENT_KEY_UP) {
                if (ev.key.key == SDLK_SPACE) {
                    spaceHeld = false;
                    if (!mouseHeld) {
                        world.setInputHeld(false, &audio);
                    }
                }
            }
        }

        Uint64 nowNS = SDL_GetTicksNS();
        float dt = static_cast<float>(nowNS - prevNS) * 1e-9f;
        prevNS = nowNS;

        world.stepFrame(dt, &audio, &save);

        void* pixels = nullptr;
        int pitch = 0;
        if (frameTex && SDL_LockTexture(frameTex, nullptr, &pixels, &pitch)) {
            cairo_surface_t* surf = cairo_image_surface_create_for_data(
                static_cast<unsigned char*>(pixels),
                CAIRO_FORMAT_ARGB32,
                winW, winH, pitch
            );
            cairo_t* cr = cairo_create(surf);
            renderer.render(cr, winW, winH, world, save, creator, levelSelectPage, mouseX, mouseY);
            cairo_surface_flush(surf);
            cairo_destroy(cr);
            cairo_surface_destroy(surf);
            SDL_UnlockTexture(frameTex);

            SDL_RenderClear(sdlRenderer);
            SDL_RenderTexture(sdlRenderer, frameTex, nullptr, nullptr);
            SDL_RenderPresent(sdlRenderer);
        }
    }

    sh::writeSaveData(save);
    audio.shutdown();
    if (frameTex) SDL_DestroyTexture(frameTex);
    SDL_DestroyRenderer(sdlRenderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
