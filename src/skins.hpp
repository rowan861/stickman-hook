#pragma once

#include "types.hpp"
#include <algorithm>
#include <array>
#include <string>

namespace sh {

struct SkinDef {
    int id = 0;
    std::string name;
    int unlockLevel = 1;
    bool isCustom = false;
    Color bodyColor;
    Color accentColor;
    Color trailColor;
    Color eyeColor;
    EyeStyle eyeStyle = EyeStyle::Classic;
    HatStyle hatStyle = HatStyle::None;
    PatternStyle patternStyle = PatternStyle::Solid;
    bool rainbowTrail = false;
};

inline const char* eyeStyleName(EyeStyle s) {
    static const char* names[] = {
        "Classic", "Fierce", "Shades", "Cyber Visor", "Frog Eyes", "Cyclops"
    };
    int i = std::clamp(static_cast<int>(s), 0, static_cast<int>(EyeStyle::Count) - 1);
    return names[i];
}

inline const char* hatStyleName(HatStyle s) {
    static const char* names[] = {
        "None", "Ninja Band", "Crown", "Halo", "Top Hat", "Devil Horns", "Cat Ears", "Astro Helmet"
    };
    int i = std::clamp(static_cast<int>(s), 0, static_cast<int>(HatStyle::Count) - 1);
    return names[i];
}

inline const char* patternStyleName(PatternStyle s) {
    static const char* names[] = {
        "Solid", "Spider Web", "Neon Glow", "Flame Aura", "Stripes", "Rainbow"
    };
    int i = std::clamp(static_cast<int>(s), 0, static_cast<int>(PatternStyle::Count) - 1);
    return names[i];
}

inline const std::array<SkinDef, NUM_BUILTIN_SKINS>& getSkins() {
    static const std::array<SkinDef, NUM_BUILTIN_SKINS> skins = {{
        {
            0, "Classic Red", 1, false,
            Color::fromHex(0xFF4757), Color::fromHex(0xFF6B81),
            Color::fromHex(0xFF4757), Color::fromHex(0xFFFFFF),
            EyeStyle::Classic, HatStyle::None, PatternStyle::Solid, false
        },
        {
            1, "Midnight Ninja", 1, false,
            Color::fromHex(0x1E272E), Color::fromHex(0xFF3F34),
            Color::fromHex(0xFF3F34), Color::fromHex(0xFFFFFF),
            EyeStyle::Fierce, HatStyle::NinjaHeadband, PatternStyle::Solid, false
        },
        {
            2, "Spider Hero", 1, false,
            Color::fromHex(0xE8293A), Color::fromHex(0x1E56D9),
            Color::fromHex(0x1E56D9), Color::fromHex(0xFFFFFF),
            EyeStyle::Fierce, HatStyle::None, PatternStyle::SpiderWeb, false
        },
        {
            3, "Cyber Neon", 3, false,
            Color::fromHex(0x182C61), Color::fromHex(0x00D8D6),
            Color::fromHex(0x00D8D6), Color::fromHex(0x00FFF5),
            EyeStyle::CyberVisor, HatStyle::None, PatternStyle::NeonGlow, false
        },
        {
            4, "Golden King", 6, false,
            Color::fromHex(0xF9A825), Color::fromHex(0xFFF176),
            Color::fromHex(0xFFD54F), Color::fromHex(0x2C2C54),
            EyeStyle::Classic, HatStyle::Crown, PatternStyle::Solid, false
        },
        {
            5, "Emerald Frog", 9, false,
            Color::fromHex(0x20BF6B), Color::fromHex(0xA3CB38),
            Color::fromHex(0x26DE81), Color::fromHex(0xFFFFFF),
            EyeStyle::FrogGoogly, HatStyle::None, PatternStyle::Solid, false
        },
        {
            6, "Sunset Flame", 12, false,
            Color::fromHex(0xFA8231), Color::fromHex(0xFED330),
            Color::fromHex(0xFD9644), Color::fromHex(0xFFF5D6),
            EyeStyle::Fierce, HatStyle::None, PatternStyle::FlameAura, false
        },
        {
            7, "Cosmic Astro", 15, false,
            Color::fromHex(0x5F27CD), Color::fromHex(0x48DBFB),
            Color::fromHex(0x9B59B6), Color::fromHex(0x48DBFB),
            EyeStyle::CyberVisor, HatStyle::AstroHelmet, PatternStyle::NeonGlow, false
        },
        {
            8, "Phantom Ghost", 18, false,
            Color::fromHex(0xDFE6E9), Color::fromHex(0x74B9FF),
            Color::fromHex(0xB2BEC3), Color::fromHex(0x2D3436),
            EyeStyle::Classic, HatStyle::Halo, PatternStyle::NeonGlow, false
        },
        {
            9, "Prism Rainbow", 22, false,
            Color::fromHex(0xFF5E57), Color::fromHex(0x3C40C6),
            Color::fromHex(0x0BE881), Color::fromHex(0xFFFFFF),
            EyeStyle::Shades, HatStyle::None, PatternStyle::RainbowCycle, true
        }
    }};
    return skins;
}

inline SkinDef customToSkinDef(const CustomSkinData& c, int slotIndex) {
    SkinDef s;
    s.id = NUM_BUILTIN_SKINS + slotIndex;
    s.name = c.name.empty() ? ("Custom " + std::to_string(slotIndex + 1)) : c.name;
    s.unlockLevel = 1;
    s.isCustom = true;
    s.bodyColor = c.bodyColor;
    s.accentColor = c.accentColor;
    s.trailColor = c.trailColor;
    s.eyeColor = c.eyeColor;
    s.eyeStyle = c.eyeStyle;
    s.hatStyle = c.hatStyle;
    s.patternStyle = c.patternStyle;
    s.rainbowTrail = c.rainbowTrail;
    return s;
}

inline bool isSkinUnlocked(const SaveData& save, int skinId) {
    if (skinId >= NUM_BUILTIN_SKINS) {
        int slot = skinId - NUM_BUILTIN_SKINS;
        return slot >= 0 && slot < static_cast<int>(save.customSkins.size());
    }
    if (skinId < 0 || skinId >= NUM_BUILTIN_SKINS) return false;
    return save.highestUnlocked >= getSkins()[skinId].unlockLevel;
}

inline SkinDef getActiveSkin(const SaveData& save) {
    if (save.selectedSkin >= NUM_BUILTIN_SKINS) {
        int slot = save.selectedSkin - NUM_BUILTIN_SKINS;
        if (slot >= 0 && slot < static_cast<int>(save.customSkins.size())) {
            return customToSkinDef(save.customSkins[slot], slot);
        }
    }
    int idx = std::clamp(save.selectedSkin, 0, NUM_BUILTIN_SKINS - 1);
    return getSkins()[idx];
}

inline CustomSkinData makeDefaultCustomSkin(int index) {
    CustomSkinData d;
    d.name = "Custom #" + std::to_string(index + 1);
    d.bodyColor = Color::fromHex(0x1E90FF);
    d.accentColor = Color::fromHex(0xFFD32A);
    d.trailColor = Color::fromHex(0x00D8D6);
    d.eyeColor = Color::fromHex(0xFFFFFF);
    d.eyeStyle = EyeStyle::Classic;
    d.hatStyle = HatStyle::Crown;
    d.patternStyle = PatternStyle::Solid;
    d.rainbowTrail = false;
    return d;
}

inline const std::array<unsigned int, 18>& getCreatorSwatches() {
    static constexpr std::array<unsigned int, 18> swatches = {
        0xFF4757, 0xFF6B81, 0xFF6348, 0xFFA502, 0xFFD32A, 0x2ED573,
        0x1ABC9C, 0x00D8D6, 0x1E90FF, 0x3742FA, 0x5F27CD, 0xA55EEA,
        0xFF9FF3, 0xFFFFFF, 0xDFE4EA, 0x747D8C, 0x2F3640, 0x11151C
    };
    return swatches;
}

inline CustomSkinData makeRandomCustomSkin(uint32_t& rng) {
    static constexpr unsigned int swatches[] = {
        0xFF4757, 0xFF6B81, 0xFFA502, 0xFFD32A, 0x2ED573, 0x1ABC9C,
        0x1E90FF, 0x3742FA, 0xA55EEA, 0xFF6348, 0x00D8D6, 0x2F3640
    };
    auto nextU = [&]() {
        rng = rng * 1664525u + 1013904223u;
        return rng >> 8;
    };
    static const char* names[] = {
        "Turbo", "Viper", "Nova", "Blaze", "Volt", "Shadow", "Pixel", "Comet", "Ace", "Sonic"
    };
    CustomSkinData d;
    d.name = std::string(names[nextU() % 10]) + " " + std::to_string((nextU() % 99) + 1);
    d.bodyColor = Color::fromHex(swatches[nextU() % 12]);
    d.accentColor = Color::fromHex(swatches[nextU() % 12]);
    d.trailColor = d.accentColor;
    d.eyeColor = Color::fromHex(0xFFFFFF);
    d.eyeStyle = static_cast<EyeStyle>(nextU() % static_cast<unsigned>(EyeStyle::Count));
    d.hatStyle = static_cast<HatStyle>(nextU() % static_cast<unsigned>(HatStyle::Count));
    d.patternStyle = static_cast<PatternStyle>(nextU() % static_cast<unsigned>(PatternStyle::Count));
    d.rainbowTrail = (nextU() % 4 == 0);
    return d;
}

} // namespace sh
