#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace sh {

constexpr float PI = 3.14159265358979323846f;
constexpr int NUM_BUILTIN_SKINS = 10;
constexpr int MAX_CUSTOM_SKINS = 5;
constexpr int LEVELS_PER_PAGE = 30;

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    Vec2() = default;
    constexpr Vec2(float x_, float y_) : x(x_), y(y_) {}

    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
    Vec2 operator/(float s) const { return {x / s, y / s}; }
    Vec2& operator+=(const Vec2& o) { x += o.x; y += o.y; return *this; }
    Vec2& operator-=(const Vec2& o) { x -= o.x; y -= o.y; return *this; }
    Vec2& operator*=(float s) { x *= s; y *= s; return *this; }

    float dot(const Vec2& o) const { return x * o.x + y * o.y; }
    float lenSq() const { return x * x + y * y; }
    float len() const { return std::sqrt(lenSq()); }

    Vec2 norm() const {
        float l = len();
        if (l < 1e-6f) return {0.0f, 0.0f};
        return {x / l, y / l};
    }

    // 90-degree clockwise perpendicular in screen coords (+x right, +y down)
    Vec2 perp() const { return {-y, x}; }
};

inline Vec2 operator*(float s, const Vec2& v) { return {v.x * s, v.y * s}; }

struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;

    static constexpr Color fromHex(unsigned int rgb, float alpha = 1.0f) {
        return {
            ((rgb >> 16) & 0xFF) / 255.0f,
            ((rgb >> 8) & 0xFF) / 255.0f,
            (rgb & 0xFF) / 255.0f,
            alpha
        };
    }

    Color withAlpha(float alpha) const { return {r, g, b, alpha}; }
};

inline Color lerpColor(const Color& a, const Color& b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return {
        a.r + (b.r - a.r) * t,
        a.g + (b.g - a.g) * t,
        a.b + (b.b - a.b) * t,
        a.a + (b.a - a.a) * t
    };
}

enum class EyeStyle {
    Classic = 0,
    Fierce,
    Shades,
    CyberVisor,
    FrogGoogly,
    Cyclops,
    Count
};

enum class HatStyle {
    None = 0,
    NinjaHeadband,
    Crown,
    Halo,
    TopHat,
    DevilHorns,
    CatEars,
    AstroHelmet,
    Count
};

enum class PatternStyle {
    Solid = 0,
    SpiderWeb,
    NeonGlow,
    FlameAura,
    Stripes,
    RainbowCycle,
    Count
};

struct CustomSkinData {
    std::string name = "My Stickman";
    Color bodyColor = Color::fromHex(0xFF4757);
    Color accentColor = Color::fromHex(0x1E90FF);
    Color trailColor = Color::fromHex(0xFF6B81);
    Color eyeColor = Color::fromHex(0xFFFFFF);
    EyeStyle eyeStyle = EyeStyle::Classic;
    HatStyle hatStyle = HatStyle::None;
    PatternStyle patternStyle = PatternStyle::Solid;
    bool rainbowTrail = false;
};

struct SkinCreatorState {
    CustomSkinData draft;
    int editingSlot = -1; // -1 = creating new, 0..4 = editing existing custom slot
    int colorTarget = 0;  // 0=Body, 1=Accent, 2=Trail, 3=Eyes
    bool editingName = false;
    int activeSlider = -1; // -1=none, 0=R, 1=G, 2=B
};

struct ThemePalette {
    std::string name;
    Color skyTop;
    Color skyBottom;
    Color parallaxAccent;
    Color watermarkColor;
    Color hookRing;
    Color hookCore;
    Color hookActive;
    Color padPrimary;
    Color padSecondary;
    bool darkMode = false;
};

struct Hook {
    Vec2 basePos;
    Vec2 pos;
    float radius = 15.0f;
    bool moving = false;
    Vec2 moveAxis{0.0f, 1.0f};
    float moveAmp = 0.0f;
    float moveSpeed = 2.0f;
    float movePhase = 0.0f;
    float grabPulse = 0.0f;
};

struct BouncyPad {
    Vec2 pos;
    float halfW = 64.0f;
    float halfH = 14.0f;
    float angle = 0.0f;
    Color color = Color::fromHex(0x2ECC71);
    float bounceAnim = 0.0f;
    float bounceBoost = 1.0f;
};

struct Particle {
    Vec2 pos;
    Vec2 vel;
    float size = 6.0f;
    float life = 0.0f;
    float maxLife = 0.5f;
    Color color;
    float rot = 0.0f;
    float vrot = 0.0f;
    bool isConfetti = false;
    bool isRing = false;
};

struct TrailPoint {
    Vec2 pos;
    float age = 0.0f;
};

struct Player {
    Vec2 pos;
    Vec2 vel;
    float radius = 20.0f;
    bool hooked = false;
    int hookIndex = -1;
    float ropeLen = 150.0f;
    int targetHookIndex = -1;

    float morph = 0.0f;
    float ballAngle = 0.0f;
    float ballOmega = 0.0f;
    float squashX = 1.0f;
    float squashY = 1.0f;
    float legSwing = 0.0f;
    float armTrail = 0.0f;
    float scarfPhase = 0.0f;
    bool hasEverHooked = false;

    std::vector<TrailPoint> trail;
};

struct LevelDef {
    int number = 1;
    std::string name;
    int themeIndex = 0;
    Vec2 spawnPos{0.0f, 0.0f};
    float finishX = 2400.0f;
    float deathY = 650.0f;
    std::vector<Hook> hooks;
    std::vector<BouncyPad> pads;
    bool isEndless = false;
};

struct Camera {
    Vec2 pos{0.0f, 0.0f};
    float zoom = 0.90f;
    float shake = 0.0f;
};

enum class UiScreen {
    Title,
    Playing,
    Paused,
    LevelComplete,
    Failed,
    LevelSelect,
    Skins,
    SkinCreator
};

struct SaveData {
    int currentLevel = 1;
    int highestUnlocked = 1;
    int selectedSkin = 0; // 0..9 built-in, 10..14 custom
    int endlessBestMeters = 0;
    bool muted = false;
    std::unordered_map<int, float> bestTimes;
    std::vector<CustomSkinData> customSkins;
};

} // namespace sh
