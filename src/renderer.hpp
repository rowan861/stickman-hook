#pragma once

#include "physics.hpp"
#include "types.hpp"
#include <cairo/cairo.h>
#include <string>
#include <vector>

namespace sh {

enum class UiAction {
    None,
    PlayCurrent,
    PlayEndless,
    OpenLevels,
    OpenSkins,
    OpenSkinCreator,
    EditCustomSkin,
    DeleteCustomSkin,
    SaveCustomSkin,
    TestCustomSkin,
    RandomizeCustomSkin,
    SelectColorTarget,
    SelectColorSwatch,
    ToggleRainbowTrail,
    FocusSkinName,
    CycleEyeStyle,
    CycleHatStyle,
    CyclePatternStyle,
    LevelPagePrev,
    LevelPageNext,
    UnlockMoreLevels,
    Resume,
    Restart,
    NextLevel,
    MainMenu,
    ToggleMute,
    PauseGame,
    CloseModal,
    SelectLevel,
    SelectSkin
};

struct UiButton {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    UiAction action = UiAction::None;
    int param = 0;

    bool contains(float px, float py) const {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

struct UiSlider {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    int channel = 0; // 0=R, 1=G, 2=B

    bool contains(float px, float py) const {
        return px >= x - 8.0f && px <= x + w + 8.0f && py >= y - 8.0f && py <= y + h + 8.0f;
    }
};

class GameRenderer {
public:
    void render(cairo_t* cr, int width, int height,
                const GameWorld& world, const SaveData& save,
                const SkinCreatorState& creator, int levelSelectPage,
                float mouseX, float mouseY);

    const std::vector<UiButton>& buttons() const { return buttons_; }
    const std::vector<UiSlider>& sliders() const { return sliders_; }
    bool hitTest(float mx, float my, UiAction& outAction, int& outParam) const;
    int hitTestSlider(float mx, float my) const;

    static void drawRoundedRect(cairo_t* cr, double x, double y, double w, double h, double r);
    static void drawSkinCharacter(cairo_t* cr, const SkinDef& skin, float radius,
                                  float morph, float angle, float squashX, float squashY,
                                  float legSwing, float scarfPhase, float simTime,
                                  Vec2 velDir, bool isPreview = false);

private:
    void drawWorld(cairo_t* cr, int width, int height, const GameWorld& world, const SaveData& save);
    void drawHud(cairo_t* cr, int width, int height, const GameWorld& world, const SaveData& save, float mx, float my);
    void drawTitleOverlay(cairo_t* cr, int width, int height, const SaveData& save, float mx, float my, float simTime);
    void drawPauseOverlay(cairo_t* cr, int width, int height, const GameWorld& world, float mx, float my);
    void drawCompleteOverlay(cairo_t* cr, int width, int height, const GameWorld& world, float mx, float my);
    void drawFailedOverlay(cairo_t* cr, int width, int height, const GameWorld& world, const SaveData& save, float mx, float my);
    void drawLevelSelectOverlay(cairo_t* cr, int width, int height, const SaveData& save, int page, float mx, float my);
    void drawSkinsOverlay(cairo_t* cr, int width, int height, const SaveData& save, float mx, float my, float simTime);
    void drawSkinCreatorOverlay(cairo_t* cr, int width, int height, const SaveData& save,
                                const SkinCreatorState& creator, float mx, float my, float simTime);

    void addButton(float x, float y, float w, float h, UiAction action, int param = 0);
    void drawPillButton(cairo_t* cr, float x, float y, float w, float h,
                        const std::string& label, Color bg, Color fg,
                        float fontSize, float mx, float my, UiAction action, int param = 0);
    void drawIconButton(cairo_t* cr, float x, float y, float size, int iconKind,
                        bool active, bool darkBg, float mx, float my, UiAction action);

    static void drawText(cairo_t* cr, const std::string& text, double x, double y,
                         double size, Color color, bool bold = true, bool center = true);

    std::vector<UiButton> buttons_;
    std::vector<UiSlider> sliders_;
};

} // namespace sh
