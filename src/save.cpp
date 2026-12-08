#include "save.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

namespace fs = std::filesystem;

namespace sh {

namespace {

std::string colorToHex(const Color& c) {
    int r = std::clamp(static_cast<int>(std::lround(c.r * 255.0f)), 0, 255);
    int g = std::clamp(static_cast<int>(std::lround(c.g * 255.0f)), 0, 255);
    int b = std::clamp(static_cast<int>(std::lround(c.b * 255.0f)), 0, 255);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02X%02X%02X", r, g, b);
    return buf;
}

Color hexToColor(const std::string& hex, const Color& fallback) {
    if (hex.size() != 6) return fallback;
    try {
        unsigned int v = static_cast<unsigned int>(std::stoul(hex, nullptr, 16));
        return Color::fromHex(v);
    } catch (...) {
        return fallback;
    }
}

std::string sanitizeName(const std::string& s) {
    std::string out;
    for (char ch : s) {
        if (ch >= 32 && ch < 127 && ch != '=' && ch != '\n' && ch != '\r') {
            out.push_back(ch);
        }
        if (out.size() >= 18) break;
    }
    return out.empty() ? "My Stickman" : out;
}

} // namespace

std::string getDefaultSavePath() {
    const char* xdg = std::getenv("XDG_DATA_HOME");
    std::string base;
    if (xdg && xdg[0] != '\0') {
        base = xdg;
    } else {
        const char* home = std::getenv("HOME");
        base = (home && home[0] != '\0') ? (std::string(home) + "/.local/share") : "/tmp";
    }
    return base + "/stickman-hook/save.cfg";
}

SaveData loadSaveData(const std::string& path) {
    SaveData data;

    std::string target = path.empty() ? getDefaultSavePath() : path;
    std::ifstream in(target);
    if (!in.is_open()) {
        return data;
    }

    int customCount = 0;
    std::vector<std::pair<std::string, std::string>> customEntries;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);

        try {
            if (key == "currentLevel") {
                data.currentLevel = std::max(1, std::stoi(val));
            } else if (key == "highestUnlocked") {
                data.highestUnlocked = std::max(1, std::stoi(val));
            } else if (key == "selectedSkin") {
                data.selectedSkin = std::max(0, std::stoi(val));
            } else if (key == "endlessBestMeters") {
                data.endlessBestMeters = std::max(0, std::stoi(val));
            } else if (key == "muted") {
                data.muted = (std::stoi(val) != 0);
            } else if (key == "customCount") {
                customCount = std::clamp(std::stoi(val), 0, MAX_CUSTOM_SKINS);
            } else if (key.rfind("bestTime_", 0) == 0) {
                int lvl = std::stoi(key.substr(9));
                float t = std::stof(val);
                if (lvl >= 1 && t > 0.0f) {
                    data.bestTimes[lvl] = t;
                }
            } else if (key.rfind("custom_", 0) == 0) {
                customEntries.emplace_back(key, val);
            }
        } catch (...) {
            // Ignore malformed line
        }
    }

    if (customCount > 0) {
        data.customSkins.resize(static_cast<size_t>(customCount));
        for (const auto& [key, val] : customEntries) {
            // Format: custom_<idx>_<field>
            auto u1 = key.find('_', 7);
            if (u1 == std::string::npos) continue;
            try {
                int idx = std::stoi(key.substr(7, u1 - 7));
                if (idx < 0 || idx >= customCount) continue;
                std::string field = key.substr(u1 + 1);
                CustomSkinData& sk = data.customSkins[idx];
                if (field == "name") sk.name = sanitizeName(val);
                else if (field == "body") sk.bodyColor = hexToColor(val, sk.bodyColor);
                else if (field == "accent") sk.accentColor = hexToColor(val, sk.accentColor);
                else if (field == "trail") sk.trailColor = hexToColor(val, sk.trailColor);
                else if (field == "eyes") sk.eyeColor = hexToColor(val, sk.eyeColor);
                else if (field == "eyeStyle") {
                    int v = std::clamp(std::stoi(val), 0, static_cast<int>(EyeStyle::Count) - 1);
                    sk.eyeStyle = static_cast<EyeStyle>(v);
                } else if (field == "hat") {
                    int v = std::clamp(std::stoi(val), 0, static_cast<int>(HatStyle::Count) - 1);
                    sk.hatStyle = static_cast<HatStyle>(v);
                } else if (field == "pattern") {
                    int v = std::clamp(std::stoi(val), 0, static_cast<int>(PatternStyle::Count) - 1);
                    sk.patternStyle = static_cast<PatternStyle>(v);
                } else if (field == "rainbowTrail") {
                    sk.rainbowTrail = (std::stoi(val) != 0);
                }
            } catch (...) {
            }
        }
    }

    if (data.currentLevel > data.highestUnlocked) {
        data.currentLevel = data.highestUnlocked;
    }
    int maxSkinId = NUM_BUILTIN_SKINS + static_cast<int>(data.customSkins.size()) - 1;
    if (data.selectedSkin > maxSkinId) {
        data.selectedSkin = 0;
    }
    return data;
}

bool writeSaveData(const SaveData& data, const std::string& path) {
    std::string target = path.empty() ? getDefaultSavePath() : path;
    try {
        fs::path p(target);
        if (p.has_parent_path()) {
            fs::create_directories(p.parent_path());
        }
        std::ofstream out(target, std::ios::trunc);
        if (!out.is_open()) return false;

        out << "# Stickman Hook PC Save Data\n";
        out << "currentLevel=" << std::max(1, data.currentLevel) << "\n";
        out << "highestUnlocked=" << std::max(1, data.highestUnlocked) << "\n";
        out << "selectedSkin=" << std::max(0, data.selectedSkin) << "\n";
        out << "endlessBestMeters=" << std::max(0, data.endlessBestMeters) << "\n";
        out << "muted=" << (data.muted ? 1 : 0) << "\n";

        int cCount = std::min(static_cast<int>(data.customSkins.size()), MAX_CUSTOM_SKINS);
        out << "customCount=" << cCount << "\n";
        for (int i = 0; i < cCount; ++i) {
            const CustomSkinData& sk = data.customSkins[i];
            out << "custom_" << i << "_name=" << sanitizeName(sk.name) << "\n";
            out << "custom_" << i << "_body=" << colorToHex(sk.bodyColor) << "\n";
            out << "custom_" << i << "_accent=" << colorToHex(sk.accentColor) << "\n";
            out << "custom_" << i << "_trail=" << colorToHex(sk.trailColor) << "\n";
            out << "custom_" << i << "_eyes=" << colorToHex(sk.eyeColor) << "\n";
            out << "custom_" << i << "_eyeStyle=" << static_cast<int>(sk.eyeStyle) << "\n";
            out << "custom_" << i << "_hat=" << static_cast<int>(sk.hatStyle) << "\n";
            out << "custom_" << i << "_pattern=" << static_cast<int>(sk.patternStyle) << "\n";
            out << "custom_" << i << "_rainbowTrail=" << (sk.rainbowTrail ? 1 : 0) << "\n";
        }

        // Write best times sorted by level number
        std::map<int, float> sortedTimes(data.bestTimes.begin(), data.bestTimes.end());
        for (const auto& [lvl, t] : sortedTimes) {
            if (lvl >= 1 && t > 0.0f) {
                out << "bestTime_" << lvl << "=" << t << "\n";
            }
        }
        return out.good();
    } catch (...) {
        return false;
    }
}

} // namespace sh
