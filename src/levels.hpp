#pragma once

#include "types.hpp"
#include <array>
#include <cstdint>
#include <string>

namespace sh {

const std::array<ThemePalette, 6>& getPalettes();
const ThemePalette& getPalette(int themeIndex);

float getLevelDifficulty(int levelNumber);
std::string getDifficultyTierName(int levelNumber);

LevelDef buildLevel(int levelNumber);
LevelDef buildTitleDemoLevel();
LevelDef buildEndlessStart(uint32_t seed = 42u);

class EndlessGenerator {
public:
    void reset(uint32_t seed = 1337u);
    void update(LevelDef& level, float playerX);

private:
    float nextRand01();
    float randRange(float lo, float hi);

    uint32_t rng_ = 1337u;
    float nextHookX_ = 175.0f;
    float prevHookY_ = -40.0f;
    int chunkIndex_ = 0;
};

} // namespace sh
