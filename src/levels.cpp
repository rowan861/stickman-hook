#include "levels.hpp"
#include <algorithm>
#include <cmath>

namespace sh {

const std::array<ThemePalette, 6>& getPalettes() {
    static const std::array<ThemePalette, 6> palettes = {{
        // 0: Classic Sky Studio
        {
            "Sky Studio",
            Color::fromHex(0xDCEEFB),
            Color::fromHex(0xF6FBFF),
            Color::fromHex(0xCBE3F5),
            Color::fromHex(0xB8D4EA, 0.45f),
            Color::fromHex(0x4C5C68),
            Color::fromHex(0xFFFFFF),
            Color::fromHex(0xFF4757),
            Color::fromHex(0x2ECC71),
            Color::fromHex(0x1ABC9C),
            false
        },
        // 1: Sunset Peach
        {
            "Sunset Peach",
            Color::fromHex(0xFDE2D2),
            Color::fromHex(0xFFF6EE),
            Color::fromHex(0xF8CBB3),
            Color::fromHex(0xEDB79A, 0.45f),
            Color::fromHex(0x5C4742),
            Color::fromHex(0xFFFDF9),
            Color::fromHex(0xFF5252),
            Color::fromHex(0xFF9F1A),
            Color::fromHex(0xFF5E57),
            false
        },
        // 2: Mint Fresh
        {
            "Mint Fresh",
            Color::fromHex(0xD3F6EC),
            Color::fromHex(0xF4FFFB),
            Color::fromHex(0xB8EBD9),
            Color::fromHex(0x9FDDC8, 0.45f),
            Color::fromHex(0x3B5952),
            Color::fromHex(0xFFFFFF),
            Color::fromHex(0xFF4757),
            Color::fromHex(0x00B894),
            Color::fromHex(0x0984E3),
            false
        },
        // 3: Lavender Dusk
        {
            "Lavender Dusk",
            Color::fromHex(0xE6DFFF),
            Color::fromHex(0xF8F5FF),
            Color::fromHex(0xD3C6FB),
            Color::fromHex(0xC0AFF2, 0.45f),
            Color::fromHex(0x4A4063),
            Color::fromHex(0xFFFFFF),
            Color::fromHex(0xFF3F6C),
            Color::fromHex(0xA55EEA),
            Color::fromHex(0x26DE81),
            false
        },
        // 4: Cyber Midnight
        {
            "Cyber Midnight",
            Color::fromHex(0x161D35),
            Color::fromHex(0x252E4D),
            Color::fromHex(0x1E2745),
            Color::fromHex(0x334069, 0.45f),
            Color::fromHex(0x8FA4D6),
            Color::fromHex(0x1E2745),
            Color::fromHex(0xFF476F),
            Color::fromHex(0x00D2D3),
            Color::fromHex(0xFF9FF3),
            true
        },
        // 5: Golden Hour
        {
            "Golden Hour",
            Color::fromHex(0xFFEAA7),
            Color::fromHex(0xFFFDF2),
            Color::fromHex(0xF9DB7F),
            Color::fromHex(0xE8C45E, 0.45f),
            Color::fromHex(0x574B36),
            Color::fromHex(0xFFFFFF),
            Color::fromHex(0xEE5253),
            Color::fromHex(0x10AC84),
            Color::fromHex(0xFF9F43),
            false
        }
    }};
    return palettes;
}

const ThemePalette& getPalette(int themeIndex) {
    const auto& p = getPalettes();
    int idx = ((themeIndex % static_cast<int>(p.size())) + static_cast<int>(p.size())) % static_cast<int>(p.size());
    return p[idx];
}

float getLevelDifficulty(int levelNumber) {
    if (levelNumber <= 15) {
        return std::clamp((levelNumber - 1) / 14.0f * 0.22f, 0.0f, 0.22f);
    }
    return std::clamp(std::log2(1.0f + (levelNumber - 15) * 0.14f) / 4.2f, 0.05f, 1.0f);
}

std::string getDifficultyTierName(int levelNumber) {
    if (levelNumber <= 15) return "ROOKIE";
    if (levelNumber <= 35) return "ACROBAT";
    if (levelNumber <= 65) return "PRO";
    if (levelNumber <= 100) return "MASTER";
    if (levelNumber <= 200) return "INSANE";
    return "LEGENDARY";
}

namespace {

uint32_t hashLevelSeed(int n) {
    uint32_t x = static_cast<uint32_t>(n) * 0x9E3779B1u + 0x85EBCA77u;
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x ? x : 0xCAFE1234u;
}

float nextRng01(uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    return static_cast<float>(state >> 8) / 16777216.0f;
}

float randRngRange(uint32_t& state, float lo, float hi) {
    return lo + (hi - lo) * nextRng01(state);
}

void addHook(LevelDef& lvl, float x, float y) {
    Hook h;
    h.basePos = {x, y};
    h.pos = {x, y};
    h.radius = 15.0f;
    lvl.hooks.push_back(h);
}

void addMovingHook(LevelDef& lvl, float x, float y, Vec2 axis, float amp, float speed, float phase = 0.0f) {
    Hook h;
    h.basePos = {x, y};
    h.pos = {x, y};
    h.radius = 15.0f;
    h.moving = true;
    h.moveAxis = axis.norm();
    h.moveAmp = amp;
    h.moveSpeed = speed;
    h.movePhase = phase;
    lvl.hooks.push_back(h);
}

void addPad(LevelDef& lvl, float x, float y, float halfW, float angleDeg, Color color, float boost = 1.0f) {
    BouncyPad p;
    p.pos = {x, y};
    p.halfW = halfW;
    p.halfH = 14.0f;
    p.angle = angleDeg * (PI / 180.0f);
    p.color = color;
    p.bounceBoost = boost;
    lvl.pads.push_back(p);
}

void addStarterPad(LevelDef& lvl, const ThemePalette& pal) {
    addPad(lvl, 20.0f, 278.0f, 108.0f, 0.0f, pal.padPrimary, 1.02f);
}

struct HookSpec {
    float dx;
    float y;
    bool moving = false;
    Vec2 axis{0.0f, 1.0f};
    float amp = 0.0f;
    float speed = 2.0f;
    float phase = 0.0f;
};

struct CourseCursor {
    float x = 0.0f;
    float prevY = -65.0f;
};

enum class SectionKind {
    SmoothWave = 0,
    SkyArcs,
    TrampolineCanyon,
    TurboSpeedway,
    PistonGauntlet,
    ApexClimbDrop
};

void appendSpecList(LevelDef& lvl, CourseCursor& cur, const std::vector<HookSpec>& specs) {
    for (const auto& s : specs) {
        cur.x += s.dx;
        if (s.moving) {
            addMovingHook(lvl, cur.x, s.y, s.axis, s.amp, s.speed, s.phase);
        } else {
            addHook(lvl, cur.x, s.y);
        }
        cur.prevY = s.y;
    }
}

void appendSection(LevelDef& lvl, CourseCursor& cur, SectionKind kind, int count,
                   float diff, bool allowMoving, uint32_t& rng, const ThemePalette& pal) {
    for (int i = 0; i < count; ++i) {
        float dx = 330.0f;
        float y = -80.0f;
        bool moving = false;
        Vec2 axis{0.0f, 1.0f};
        float amp = 55.0f;
        float spd = 2.2f + diff * 0.9f;
        float phase = randRngRange(rng, 0.0f, 6.28f);

        switch (kind) {
            case SectionKind::SmoothWave: {
                dx = randRngRange(rng, 305.0f + diff * 26.0f, 338.0f + diff * 34.0f);
                y = -75.0f + std::sin(i * 0.85f) * (35.0f + diff * 30.0f) + randRngRange(rng, -16.0f, 16.0f);
                if (allowMoving && (i % 4 == 2) && nextRng01(rng) < (0.20f + diff * 0.25f)) {
                    moving = true;
                    axis = {0.0f, 1.0f};
                    amp = 48.0f + diff * 18.0f;
                }
                break;
            }
            case SectionKind::SkyArcs: {
                dx = randRngRange(rng, 315.0f + diff * 25.0f, 355.0f + diff * 28.0f);
                float swing = 52.0f + diff * 36.0f;
                y = (i % 2 == 0) ? (-92.0f - swing * 0.65f) : (-45.0f + swing * 0.60f);
                y += randRngRange(rng, -14.0f, 14.0f);
                if (allowMoving && (i % 3 == 1) && nextRng01(rng) < (0.25f + diff * 0.35f)) {
                    moving = true;
                    axis = {0.0f, 1.0f};
                    amp = 52.0f + diff * 18.0f;
                }
                break;
            }
            case SectionKind::TrampolineCanyon: {
                dx = randRngRange(rng, 332.0f + diff * 22.0f, 372.0f + diff * 18.0f);
                y = -110.0f + std::cos(i * 1.1f) * 42.0f;
                if (i % 2 == 1) {
                    float padX = cur.x + dx * 0.48f;
                    float padY = randRngRange(rng, 255.0f, 290.0f);
                    float halfW = std::clamp(94.0f - diff * 22.0f, 70.0f, 94.0f);
                    Color c = (i % 4 == 1) ? pal.padSecondary : pal.padPrimary;
                    addPad(lvl, padX, padY, halfW, randRngRange(rng, 16.0f, 24.0f), c, 1.14f + diff * 0.08f);
                }
                break;
            }
            case SectionKind::TurboSpeedway: {
                dx = randRngRange(rng, 345.0f + diff * 20.0f, 388.0f);
                y = -85.0f + randRngRange(rng, -24.0f, 24.0f);
                if (allowMoving && (i % 3 == 2) && nextRng01(rng) < (0.30f + diff * 0.35f)) {
                    moving = true;
                    axis = {1.0f, 0.0f};
                    amp = 42.0f;
                    dx = std::min(dx, 352.0f);
                }
                break;
            }
            case SectionKind::PistonGauntlet: {
                dx = randRngRange(rng, 318.0f + diff * 24.0f, 354.0f + diff * 24.0f);
                y = -82.0f + std::sin(i * 0.9f) * 44.0f;
                if (allowMoving && (i % 2 == 0 || nextRng01(rng) < 0.45f + diff * 0.35f)) {
                    moving = true;
                    float roll = nextRng01(rng);
                    if (roll < 0.30f) {
                        axis = {1.0f, 0.0f};
                        amp = 44.0f;
                        dx = std::min(dx, 350.0f);
                    } else if (roll < 0.62f) {
                        axis = {0.707f, 0.707f};
                        amp = 54.0f + diff * 14.0f;
                    } else {
                        axis = {0.0f, 1.0f};
                        amp = 58.0f + diff * 18.0f;
                    }
                    spd = randRngRange(rng, 2.2f + diff * 0.5f, 2.8f + diff * 0.8f);
                    phase = i * 1.57f;
                }
                break;
            }
            case SectionKind::ApexClimbDrop: {
                dx = randRngRange(rng, 316.0f + diff * 25.0f, 358.0f + diff * 24.0f);
                float t = static_cast<float>(i) / std::max(1, count - 1);
                y = (t < 0.6f) ? (-45.0f - (t / 0.6f) * 135.0f) : (-180.0f + ((t - 0.6f) / 0.4f) * 155.0f);
                y += randRngRange(rng, -15.0f, 15.0f);
                if (allowMoving && i == count / 2) {
                    moving = true;
                    axis = {0.0f, 1.0f};
                    amp = 56.0f;
                }
                break;
            }
        }

        // Strict reachability & vertical-step clamping
        y = std::clamp(y, -195.0f, 35.0f);
        if (y - cur.prevY > 118.0f) y = cur.prevY + 118.0f;
        if (y - cur.prevY < -118.0f) y = cur.prevY - 118.0f;
        y = std::clamp(y, -195.0f, 35.0f);

        if (std::abs(y - cur.prevY) > 95.0f) {
            dx = std::min(dx, 360.0f);
        }

        cur.x += dx;
        if (moving) {
            addMovingHook(lvl, cur.x, y, axis, std::min(amp, 78.0f), spd, phase);
        } else {
            addHook(lvl, cur.x, y);
        }

        // Add occasional safety / launch pad on steep climbs
        if ((y - cur.prevY) < -76.0f && kind != SectionKind::TrampolineCanyon) {
            float halfW = std::clamp(92.0f - diff * 18.0f, 72.0f, 92.0f);
            addPad(lvl, cur.x - dx * 0.48f, 282.0f, halfW, 18.0f, pal.padSecondary, 1.15f);
        }

        cur.prevY = y;
    }
}

} // namespace

LevelDef buildLevel(int levelNumber) {
    int n = std::max(1, levelNumber);
    LevelDef lvl;
    lvl.number = n;
    lvl.themeIndex = ((n - 1) / 5) % 6;
    lvl.spawnPos = {0.0f, 150.0f};
    lvl.deathY = 620.0f;
    lvl.isEndless = false;

    const ThemePalette& pal = getPalette(lvl.themeIndex);
    addStarterPad(lvl, pal);

    CourseCursor cur;
    uint32_t rng = hashLevelSeed(n);
    float diff = getLevelDifficulty(n);

    if (n <= 15) {
        // Curated opening signatures for Levels 1..15, extended with multi-section ~30s runs
        static const char* names1to15[] = {
            "First Swing", "Easy Rhythm", "Trampoline Hop", "Sky Arcs", "Bounce Boost",
            "High & Low", "Speedway", "Spring Staircase", "Moving Rhythm", "Sunset Slingshot",
            "Mint Breeze", "Pendulum Drop", "Twin Pistons", "Turbo Corridor", "Ricochet Valley"
        };
        lvl.name = names1to15[n - 1];

        switch (n) {
            case 1:
                appendSpecList(lvl, cur, {{175, -55}, {300, -70}, {310, -55}, {300, -75}, {300, -60}});
                addPad(lvl, 620, 290, 98, 6, pal.padSecondary, 1.05f);
                appendSection(lvl, cur, SectionKind::SmoothWave, 24, 0.0f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TrampolineCanyon, 20, 0.0f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::SmoothWave, 20, 0.0f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::SkyArcs, 18, 0.0f, false, rng, pal);
                break;

            case 2:
                appendSpecList(lvl, cur, {{180, -60}, {315, -100}, {320, -30}, {315, -95}, {320, -45}, {310, -85}});
                addPad(lvl, 820, 300, 92, 10, pal.padSecondary, 1.06f);
                appendSection(lvl, cur, SectionKind::SmoothWave, 22, 0.03f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::SkyArcs, 22, 0.04f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TrampolineCanyon, 18, 0.05f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::SmoothWave, 20, 0.05f, false, rng, pal);
                break;

            case 3:
                appendSpecList(lvl, cur, {{175, -50}, {310, -90}, {360, -25}, {330, -110}, {320, -60}, {310, -95}});
                addPad(lvl, 650, 275, 92, 16, pal.padSecondary, 1.12f);
                appendSection(lvl, cur, SectionKind::TrampolineCanyon, 22, 0.05f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::SmoothWave, 22, 0.05f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TrampolineCanyon, 20, 0.06f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::SkyArcs, 20, 0.06f, false, rng, pal);
                break;

            case 4:
                appendSpecList(lvl, cur, {{180, -75}, {330, -145}, {330, -20}, {340, -140}, {330, -35}, {325, -125}});
                addPad(lvl, 840, 310, 90, 15, pal.padSecondary, 1.10f);
                appendSection(lvl, cur, SectionKind::SkyArcs, 22, 0.06f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::ApexClimbDrop, 22, 0.07f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TrampolineCanyon, 20, 0.07f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::SmoothWave, 22, 0.07f, false, rng, pal);
                break;

            case 5:
                appendSpecList(lvl, cur, {{175, -60}, {340, -110}, {360, -155}, {350, -35}, {340, -125}, {335, -60}});
                addPad(lvl, 510, 265, 95, 20, pal.padSecondary, 1.16f);
                appendSection(lvl, cur, SectionKind::TrampolineCanyon, 22, 0.08f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TurboSpeedway, 24, 0.08f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::SkyArcs, 22, 0.09f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::ApexClimbDrop, 20, 0.09f, false, rng, pal);
                break;

            case 6:
                appendSpecList(lvl, cur, {{180, -40}, {330, -160}, {320, 40}, {335, -155}, {325, 35}, {330, -140}});
                addPad(lvl, 1140, 315, 88, 14, pal.padSecondary, 1.10f);
                appendSection(lvl, cur, SectionKind::SkyArcs, 24, 0.10f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TrampolineCanyon, 22, 0.10f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::ApexClimbDrop, 22, 0.10f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TurboSpeedway, 22, 0.10f, false, rng, pal);
                break;

            case 7:
                appendSpecList(lvl, cur, {{185, -80}, {355, -85}, {365, -90}, {360, -85}, {365, -95}, {355, -80}});
                addPad(lvl, 920, 305, 90, 22, pal.padSecondary, 1.16f);
                appendSection(lvl, cur, SectionKind::TurboSpeedway, 24, 0.11f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TrampolineCanyon, 22, 0.11f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TurboSpeedway, 24, 0.12f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::SkyArcs, 22, 0.12f, false, rng, pal);
                break;

            case 8:
                appendSpecList(lvl, cur, {{180, -50}, {375, -120}, {375, -170}, {350, -65}, {375, -145}, {340, -85}});
                addPad(lvl, 540, 265, 96, 18, pal.padSecondary, 1.15f);
                addPad(lvl, 910, 220, 90, 20, pal.padPrimary, 1.18f);
                appendSection(lvl, cur, SectionKind::ApexClimbDrop, 22, 0.12f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TrampolineCanyon, 24, 0.13f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::SkyArcs, 24, 0.13f, false, rng, pal);
                appendSection(lvl, cur, SectionKind::TurboSpeedway, 22, 0.13f, false, rng, pal);
                break;

            case 9:
                appendSpecList(lvl, cur, {
                    {180, -60},
                    {330, -85, true, {0, 1}, 65.0f, 2.2f, 0.0f},
                    {330, -70},
                    {335, -95, true, {0, 1}, 75.0f, 2.4f, 1.6f},
                    {330, -60},
                    {330, -105, true, {0, 1}, 65.0f, 2.5f, 3.1f}
                });
                appendSection(lvl, cur, SectionKind::SmoothWave, 22, 0.14f, true, rng, pal);
                appendSection(lvl, cur, SectionKind::PistonGauntlet, 24, 0.14f, true, rng, pal);
                appendSection(lvl, cur, SectionKind::TrampolineCanyon, 22, 0.15f, true, rng, pal);
                appendSection(lvl, cur, SectionKind::SkyArcs, 22, 0.15f, true, rng, pal);
                break;

            case 10:
                appendSpecList(lvl, cur, {
                    {180, -70},
                    {345, -120},
                    {345, -45, true, {1, 0}, 50.0f, 2.4f, 0.0f},
                    {350, -135},
                    {345, -55, true, {1, 0}, 50.0f, 2.6f, 2.0f},
                    {345, -130}
                });
                addPad(lvl, 860, 290, 90, 18, pal.padSecondary, 1.14f);
                appendSection(lvl, cur, SectionKind::SkyArcs, 24, 0.16f, true, rng, pal);
                appendSection(lvl, cur, SectionKind::PistonGauntlet, 24, 0.16f, true, rng, pal);
                appendSection(lvl, cur, SectionKind::TurboSpeedway, 24, 0.17f, true, rng, pal);
                appendSection(lvl, cur, SectionKind::ApexClimbDrop, 22, 0.17f, true, rng, pal);
                break;

            default: {
                // Levels 11..15: ~96-102 total hooks (~28-32s)
                appendSpecList(lvl, cur, {{182, -65}});
                SectionKind pool[6] = {
                    SectionKind::SkyArcs,
                    SectionKind::PistonGauntlet,
                    SectionKind::TrampolineCanyon,
                    SectionKind::TurboSpeedway,
                    SectionKind::ApexClimbDrop,
                    SectionKind::SmoothWave
                };
                for (int s = 0; s < 6; ++s) {
                    SectionKind k = pool[(n + s * 2) % 6];
                    int secCount = 16 + (s % 2);
                    appendSection(lvl, cur, k, secCount, diff, true, rng, pal);
                }
                break;
            }
        }
        lvl.finishX = cur.x + 295.0f;
    } else {
        // Infinite deterministic escalating ~30-second courses (Levels 16 -> infinity)
        static const char* prefixes[] = {
            "Sky", "Neon", "Solar", "Turbo", "Hyper", "Apex", "Prism", "Pulse",
            "Cloud", "Nova", "Storm", "Orbit", "Zenith", "Aero", "Drift", "Vortex"
        };
        static const char* nouns[] = {
            "Rush", "Swing", "Gauntlet", "Canyon", "Horizon", "Leap", "Climb", "Dash",
            "Cascade", "Matrix", "Corridor", "Ascent", "Slingshot", "Trial", "Run", "Summit"
        };

        std::string pfx = prefixes[static_cast<int>(nextRng01(rng) * 16.0f) % 16];
        std::string nn = nouns[static_cast<int>(nextRng01(rng) * 16.0f) % 16];
        lvl.name = (n % 10 == 0) ? (pfx + " Boss") : (pfx + " " + nn);

        // Total hooks scale from ~100 (Lv 16) up to ~118 (Lv 150+), +8 on milestone 10th levels
        int totalHooks = 100 + static_cast<int>(std::round(diff * 18.0f));
        if (n % 10 == 0) totalHooks += 8;
        totalHooks = std::clamp(totalHooks, 100, 126);

        // First hook guaranteed reachable from starter pad
        float firstDx = randRngRange(rng, 174.0f, 192.0f);
        float firstY = randRngRange(rng, -85.0f, -52.0f);
        appendSpecList(lvl, cur, {{firstDx, firstY}});

        int remaining = totalHooks - 1;
        int secIdx = 0;
        while (remaining > 0) {
            int secCount = std::min(remaining, 11 + static_cast<int>(nextRng01(rng) * 5.0f));
            if (remaining - secCount < 6) secCount = remaining;

            // Bias toward harder sections (PistonGauntlet, SkyArcs, TurboSpeedway) as diff climbs
            int pick = static_cast<int>(nextRng01(rng) * 6.0f);
            if (diff > 0.45f && pick == 0) {
                pick = (secIdx % 2 == 0) ? 4 : 3; // PistonGauntlet or TurboSpeedway
            }
            SectionKind kind = static_cast<SectionKind>(pick % 6);
            appendSection(lvl, cur, kind, secCount, diff, true, rng, pal);
            remaining -= secCount;
            ++secIdx;
        }

        lvl.finishX = cur.x + 290.0f + diff * 35.0f;
    }

    return lvl;
}

LevelDef buildTitleDemoLevel() {
    LevelDef lvl;
    lvl.number = 0;
    lvl.name = "Demo";
    lvl.themeIndex = 0;
    lvl.spawnPos = {0.0f, 140.0f};
    lvl.deathY = 660.0f;
    lvl.isEndless = true;

    const ThemePalette& pal = getPalette(0);
    addStarterPad(lvl, pal);

    float x = 0.0f;
    for (int i = 0; i < 40; ++i) {
        x += (i == 0) ? 180.0f : 335.0f;
        float y = -80.0f + std::sin(i * 1.1f) * 65.0f;
        if (i % 4 == 2) {
            addMovingHook(lvl, x, y, {0.0f, 1.0f}, 55.0f, 2.2f, i * 0.9f);
        } else {
            addHook(lvl, x, y);
        }
        if (i > 0 && i % 5 == 0) {
            addPad(lvl, x + 150.0f, 285.0f, 92.0f, 18.0f, pal.padSecondary, 1.15f);
        }
    }
    lvl.finishX = 9999999.0f;
    return lvl;
}

void EndlessGenerator::reset(uint32_t seed) {
    rng_ = seed ? seed : 1337u;
    nextHookX_ = 180.0f;
    prevHookY_ = -65.0f;
    chunkIndex_ = 0;
}

float EndlessGenerator::nextRand01() {
    rng_ = rng_ * 1664525u + 1013904223u;
    return static_cast<float>(rng_ >> 8) / 16777216.0f;
}

float EndlessGenerator::randRange(float lo, float hi) {
    return lo + (hi - lo) * nextRand01();
}

LevelDef buildEndlessStart(uint32_t seed) {
    LevelDef lvl;
    lvl.number = 0;
    lvl.name = "Endless";
    lvl.themeIndex = 0;
    lvl.spawnPos = {0.0f, 150.0f};
    lvl.finishX = 1e9f;
    lvl.deathY = 630.0f;
    lvl.isEndless = true;

    const ThemePalette& pal = getPalette(0);
    addStarterPad(lvl, pal);

    EndlessGenerator gen;
    gen.reset(seed);
    gen.update(lvl, 0.0f);
    return lvl;
}

void EndlessGenerator::update(LevelDef& level, float playerX) {
    const ThemePalette& pal = getPalette(level.themeIndex);

    while (nextHookX_ < playerX + 2400.0f) {
        float diff = std::clamp(static_cast<float>(chunkIndex_) / 45.0f, 0.0f, 1.0f);
        float y = std::clamp(prevHookY_ + randRange(-110.0f, 110.0f), -190.0f, 25.0f);

        bool moving = (chunkIndex_ >= 3) && (nextRand01() < (0.18f + diff * 0.35f));
        if (moving) {
            Vec2 axis = (nextRand01() < 0.65f) ? Vec2{0.0f, 1.0f} : Vec2{1.0f, 0.0f};
            float amp = randRange(48.0f, 82.0f);
            float spd = randRange(2.1f, 3.1f + diff * 0.6f);
            addMovingHook(level, nextHookX_, y, axis, amp, spd, randRange(0.0f, 6.28f));
        } else {
            addHook(level, nextHookX_, y);
        }

        if (chunkIndex_ >= 2 && (chunkIndex_ % 4 == 2 || nextRand01() < 0.20f)) {
            float padX = nextHookX_ + randRange(120.0f, 200.0f);
            float padY = randRange(255.0f, 310.0f);
            float ang = randRange(10.0f, 24.0f);
            Color c = (chunkIndex_ % 2 == 0) ? pal.padSecondary : pal.padPrimary;
            addPad(level, padX, padY, randRange(76.0f, 96.0f), ang, c, 1.15f);
        }

        float spacing = randRange(310.0f, 365.0f + diff * 32.0f);
        nextHookX_ += spacing;
        prevHookY_ = y;
        ++chunkIndex_;
    }

    const float pruneX = playerX - 1800.0f;
    if (level.pads.size() > 24) {
        level.pads.erase(
            std::remove_if(level.pads.begin(), level.pads.end(), [pruneX](const BouncyPad& p) {
                return p.pos.x < pruneX;
            }),
            level.pads.end()
        );
    }
}

} // namespace sh
