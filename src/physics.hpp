#pragma once

#include "audio.hpp"
#include "levels.hpp"
#include "skins.hpp"
#include "types.hpp"
#include <cstdint>
#include <vector>

namespace sh {

constexpr float FIXED_DT = 1.0f / 120.0f;
constexpr float GRAVITY = 1550.0f;
constexpr float MAX_HOOK_RANGE = 470.0f;
constexpr float MIN_ROPE_LEN = 65.0f;
constexpr float PLAYER_RADIUS = 20.0f;

class GameWorld {
public:
    void startLevel(int levelNumber);
    void startEndless(uint32_t seed = 1337u);
    void startTitleDemo();

    void setInputHeld(bool held, AudioEngine* audio);
    void stepFrame(float realDt, AudioEngine* audio, SaveData* save);

    int findBestHook() const;
    void attachToHook(int idx, AudioEngine* audio);
    void releaseHook(AudioEngine* audio);

    // State accessors
    const LevelDef& level() const { return level_; }
    LevelDef& levelMut() { return level_; }
    const Player& player() const { return player_; }
    Player& playerMut() { return player_; }
    const Camera& camera() const { return camera_; }
    Camera& cameraMut() { return camera_; }
    const std::vector<Particle>& particles() const { return particles_; }

    UiScreen screen() const { return screen_; }
    void setScreen(UiScreen s) { screen_ = s; }

    float simTime() const { return simTime_; }
    float levelTime() const { return levelTime_; }
    float resultCooldown() const { return resultCooldown_; }
    float slowMoTimer() const { return slowMoTimer_; }
    int endlessMeters() const;
    int unlockedSkinNotification() const { return unlockedSkinId_; }
    float progress01() const;

    // Headless helper to simulate one fixed step directly
    void stepFixed(float dt, AudioEngine* audio, SaveData* save);

private:
    void resetPlayerAtSpawn();
    void updateMovingHooks();
    void updateCollisions(AudioEngine* audio);
    void updateParticles(float dt);
    void updateCamera(float dt);
    void updateTitleAi(AudioEngine* audio);
    void spawnBurst(Vec2 pos, Color col, int count, float minSpd, float maxSpd);
    void spawnConfettiBurst(Vec2 pos, int count);
    void spawnRing(Vec2 pos, Color col, float maxSize);
    float rand01();

    LevelDef level_;
    Player player_;
    Camera camera_;
    std::vector<Particle> particles_;
    EndlessGenerator endlessGen_;

    UiScreen screen_ = UiScreen::Title;
    float accumulator_ = 0.0f;
    float simTime_ = 0.0f;
    float levelTime_ = 0.0f;
    float trailTimer_ = 0.0f;
    float slowMoTimer_ = 0.0f;
    float timeScale_ = 1.0f;
    float resultCooldown_ = 0.0f;
    int unlockedSkinId_ = -1;
    bool inputDesired_ = false;
    uint32_t rng_ = 0xCAFEBABEu;
};

} // namespace sh
