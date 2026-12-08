#include "renderer.hpp"
#include "levels.hpp"
#include <pango/pangocairo.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <sstream>

namespace sh {

namespace {

void setSourceColor(cairo_t* cr, const Color& c) {
    cairo_set_source_rgba(cr, c.r, c.g, c.b, c.a);
}

Color hsvToRgb(float h, float s, float v) {
    float c = v * s;
    float hp = std::fmod(h * 6.0f, 6.0f);
    if (hp < 0.0f) hp += 6.0f;
    float x = c * (1.0f - std::abs(std::fmod(hp, 2.0f) - 1.0f));
    float r = 0, g = 0, b = 0;
    if (hp < 1) { r = c; g = x; }
    else if (hp < 2) { r = x; g = c; }
    else if (hp < 3) { g = c; b = x; }
    else if (hp < 4) { g = x; b = c; }
    else if (hp < 5) { r = x; b = c; }
    else { r = c; b = x; }
    float m = v - c;
    return {r + m, g + m, b + m, 1.0f};
}

void drawEyesHelper(cairo_t* cr, EyeStyle style, float baseX, float baseY, float r, const Color& eyeCol, const Color& accentCol, const Color& bodyCol) {
    if (style == EyeStyle::CyberVisor) {
        setSourceColor(cr, accentCol);
        GameRenderer::drawRoundedRect(cr, baseX - r * 0.45f, baseY - r * 0.28f, r * 1.12f, r * 0.40f, r * 0.18f);
        cairo_fill(cr);
        setSourceColor(cr, Color{1, 1, 1, 0.72f});
        GameRenderer::drawRoundedRect(cr, baseX - r * 0.25f, baseY - r * 0.20f, r * 0.68f, r * 0.12f, 2.0);
        cairo_fill(cr);
    } else if (style == EyeStyle::Shades) {
        setSourceColor(cr, Color::fromHex(0x14181F));
        GameRenderer::drawRoundedRect(cr, baseX - r * 0.06f, baseY - r * 0.30f, r * 0.80f, r * 0.42f, r * 0.12f);
        cairo_fill(cr);
        // Bridge & shine
        cairo_set_line_width(cr, r * 0.10f);
        cairo_move_to(cr, baseX - r * 0.48f, baseY - r * 0.14f);
        cairo_line_to(cr, baseX - r * 0.02f, baseY - r * 0.14f);
        cairo_stroke(cr);
        setSourceColor(cr, Color{1, 1, 1, 0.55f});
        cairo_move_to(cr, baseX + r * 0.12f, baseY - r * 0.22f);
        cairo_line_to(cr, baseX + r * 0.30f, baseY + r * 0.02f);
        cairo_set_line_width(cr, r * 0.08f);
        cairo_stroke(cr);
    } else if (style == EyeStyle::FrogGoogly) {
        for (int e = 0; e < 2; ++e) {
            float ex = baseX + (e == 0 ? r * 0.12f : r * 0.52f);
            float ey = baseY - r * 0.66f;
            cairo_arc(cr, ex, ey, r * 0.30f, 0, 2 * PI);
            setSourceColor(cr, bodyCol);
            cairo_fill(cr);
            cairo_arc(cr, ex, ey, r * 0.20f, 0, 2 * PI);
            setSourceColor(cr, eyeCol);
            cairo_fill(cr);
            cairo_arc(cr, ex + r * 0.05f, ey, r * 0.10f, 0, 2 * PI);
            setSourceColor(cr, Color::fromHex(0x1E272E));
            cairo_fill(cr);
        }
    } else if (style == EyeStyle::Cyclops) {
        float ex = baseX + r * 0.32f;
        float ey = baseY - r * 0.12f;
        cairo_arc(cr, ex, ey, r * 0.34f, 0, 2 * PI);
        setSourceColor(cr, eyeCol);
        cairo_fill(cr);
        cairo_arc(cr, ex + r * 0.08f, ey, r * 0.17f, 0, 2 * PI);
        setSourceColor(cr, Color::fromHex(0x1E272E));
        cairo_fill(cr);
        cairo_arc(cr, ex + r * 0.12f, ey - r * 0.05f, r * 0.06f, 0, 2 * PI);
        setSourceColor(cr, Color{1, 1, 1, 0.9f});
        cairo_fill(cr);
    } else {
        // Classic or Fierce
        for (int e = 0; e < 2; ++e) {
            float ex = baseX + r * (e == 0 ? 0.18f : 0.50f);
            float ey = baseY - r * 0.12f;
            cairo_arc(cr, ex, ey, r * 0.18f, 0, 2 * PI);
            setSourceColor(cr, eyeCol);
            cairo_fill(cr);
            cairo_arc(cr, ex + r * 0.04f, ey, r * 0.09f, 0, 2 * PI);
            setSourceColor(cr, Color::fromHex(0x1E272E));
            cairo_fill(cr);
        }
        if (style == EyeStyle::Fierce) {
            setSourceColor(cr, bodyCol);
            cairo_set_line_width(cr, r * 0.12f);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_move_to(cr, baseX + r * 0.02f, baseY - r * 0.36f);
            cairo_line_to(cr, baseX + r * 0.66f, baseY - r * 0.24f);
            cairo_stroke(cr);
        }
    }
}

void drawHatHelper(cairo_t* cr, HatStyle hat, float cx, float topY, float r, const Color& bodyCol, const Color& accentCol) {
    cairo_save(cr);
    cairo_translate(cr, cx, topY);
    switch (hat) {
        case HatStyle::Crown: {
            setSourceColor(cr, Color::fromHex(0xFFD32A));
            cairo_move_to(cr, -r * 0.46f, 2);
            cairo_line_to(cr, -r * 0.52f, -r * 0.44f);
            cairo_line_to(cr, -r * 0.18f, -r * 0.14f);
            cairo_line_to(cr, 0, -r * 0.56f);
            cairo_line_to(cr, r * 0.18f, -r * 0.14f);
            cairo_line_to(cr, r * 0.52f, -r * 0.44f);
            cairo_line_to(cr, r * 0.46f, 2);
            cairo_close_path(cr);
            cairo_fill(cr);
            break;
        }
        case HatStyle::Halo: {
            cairo_save(cr);
            cairo_translate(cr, 0, -r * 0.34f);
            cairo_scale(cr, 1.0, 0.34);
            cairo_arc(cr, 0, 0, r * 0.56f, 0, 2 * PI);
            setSourceColor(cr, Color::fromHex(0xFFEAA7));
            cairo_set_line_width(cr, r * 0.22f);
            cairo_stroke(cr);
            cairo_restore(cr);
            break;
        }
        case HatStyle::TopHat: {
            setSourceColor(cr, Color::fromHex(0x1E272E));
            GameRenderer::drawRoundedRect(cr, -r * 0.72f, -r * 0.10f, r * 1.44f, r * 0.18f, r * 0.08f);
            cairo_fill(cr);
            GameRenderer::drawRoundedRect(cr, -r * 0.44f, -r * 0.76f, r * 0.88f, r * 0.68f, r * 0.10f);
            cairo_fill(cr);
            setSourceColor(cr, accentCol);
            cairo_rectangle(cr, -r * 0.44f, -r * 0.24f, r * 0.88f, r * 0.14f);
            cairo_fill(cr);
            break;
        }
        case HatStyle::DevilHorns: {
            setSourceColor(cr, Color::fromHex(0xFF3F34));
            for (int s = -1; s <= 1; s += 2) {
                cairo_move_to(cr, s * r * 0.24f, r * 0.10f);
                cairo_curve_to(cr, s * r * 0.55f, -r * 0.08f, s * r * 0.66f, -r * 0.36f, s * r * 0.44f, -r * 0.56f);
                cairo_curve_to(cr, s * r * 0.40f, -r * 0.26f, s * r * 0.28f, -r * 0.12f, s * r * 0.08f, r * 0.08f);
                cairo_close_path(cr);
                cairo_fill(cr);
            }
            break;
        }
        case HatStyle::CatEars: {
            for (int s = -1; s <= 1; s += 2) {
                setSourceColor(cr, bodyCol);
                cairo_move_to(cr, s * r * 0.18f, r * 0.16f);
                cairo_line_to(cr, s * r * 0.58f, -r * 0.42f);
                cairo_line_to(cr, s * r * 0.70f, r * 0.20f);
                cairo_close_path(cr);
                cairo_fill(cr);

                setSourceColor(cr, accentCol);
                cairo_move_to(cr, s * r * 0.28f, r * 0.12f);
                cairo_line_to(cr, s * r * 0.54f, -r * 0.26f);
                cairo_line_to(cr, s * r * 0.60f, r * 0.14f);
                cairo_close_path(cr);
                cairo_fill(cr);
            }
            break;
        }
        case HatStyle::AstroHelmet: {
            cairo_arc(cr, 0, r * 0.92f, r * 1.24f, 0, 2 * PI);
            setSourceColor(cr, accentCol.withAlpha(0.38f));
            cairo_set_line_width(cr, 2.8);
            cairo_stroke(cr);
            break;
        }
        default:
            break;
    }
    cairo_restore(cr);
}

} // namespace

void GameRenderer::drawRoundedRect(cairo_t* cr, double x, double y, double w, double h, double r) {
    r = std::min(r, std::min(w, h) * 0.5);
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -PI * 0.5, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, PI * 0.5);
    cairo_arc(cr, x + r, y + h - r, r, PI * 0.5, PI);
    cairo_arc(cr, x + r, y + r, r, PI, PI * 1.5);
    cairo_close_path(cr);
}

void GameRenderer::drawText(cairo_t* cr, const std::string& text, double x, double y,
                            double size, Color color, bool bold, bool center) {
    PangoLayout* layout = pango_cairo_create_layout(cr);
    PangoFontDescription* desc = pango_font_description_new();
    pango_font_description_set_family(desc, "Sans");
    pango_font_description_set_weight(desc, bold ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_SEMIBOLD);
    pango_font_description_set_absolute_size(desc, size * PANGO_SCALE);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_text(layout, text.c_str(), -1);

    int tw = 0, th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);

    cairo_save(cr);
    setSourceColor(cr, color);
    if (center) {
        cairo_move_to(cr, x - tw * 0.5, y - th * 0.5);
    } else {
        cairo_move_to(cr, x, y - th * 0.5);
    }
    pango_cairo_show_layout(cr, layout);
    cairo_restore(cr);

    pango_font_description_free(desc);
    g_object_unref(layout);
}

void GameRenderer::addButton(float x, float y, float w, float h, UiAction action, int param) {
    buttons_.push_back({x, y, w, h, action, param});
}

bool GameRenderer::hitTest(float mx, float my, UiAction& outAction, int& outParam) const {
    for (auto it = buttons_.rbegin(); it != buttons_.rend(); ++it) {
        if (it->contains(mx, my)) {
            outAction = it->action;
            outParam = it->param;
            return true;
        }
    }
    return false;
}

int GameRenderer::hitTestSlider(float mx, float my) const {
    for (const auto& s : sliders_) {
        if (s.contains(mx, my)) {
            return s.channel;
        }
    }
    return -1;
}

void GameRenderer::drawPillButton(cairo_t* cr, float x, float y, float w, float h,
                                  const std::string& label, Color bg, Color fg,
                                  float fontSize, float mx, float my, UiAction action, int param) {
    bool hovered = (mx >= x && mx <= x + w && my >= y && my <= y + h);
    float scale = hovered ? 1.03f : 1.0f;
    float cx = x + w * 0.5f;
    float cy = y + h * 0.5f;
    float dw = w * scale;
    float dh = h * scale;
    float dx = cx - dw * 0.5f;
    float dy = cy - dh * 0.5f;

    addButton(x, y, w, h, action, param);

    drawRoundedRect(cr, dx, dy + 4.0f, dw, dh, dh * 0.5);
    setSourceColor(cr, Color{0.0f, 0.0f, 0.0f, 0.16f});
    cairo_fill(cr);

    Color fill = hovered ? lerpColor(bg, Color{1, 1, 1, 1}, 0.12f) : bg;
    drawRoundedRect(cr, dx, dy, dw, dh, dh * 0.5);
    setSourceColor(cr, fill);
    cairo_fill(cr);

    drawRoundedRect(cr, dx + 3.0f, dy + 2.0f, dw - 6.0f, dh * 0.42f, dh * 0.25);
    setSourceColor(cr, Color{1.0f, 1.0f, 1.0f, 0.16f});
    cairo_fill(cr);

    drawText(cr, label, cx, cy, fontSize, fg, true, true);
}

void GameRenderer::drawIconButton(cairo_t* cr, float x, float y, float size, int iconKind,
                                  bool active, bool darkBg, float mx, float my, UiAction action) {
    bool hovered = (mx >= x && mx <= x + size && my >= y && my <= y + size);
    addButton(x, y, size, size, action, 0);

    float cx = x + size * 0.5f;
    float cy = y + size * 0.5f;
    float r = size * 0.5f * (hovered ? 1.06f : 1.0f);

    cairo_arc(cr, cx, cy + 3.0f, r, 0, 2.0 * PI);
    setSourceColor(cr, Color{0, 0, 0, 0.15f});
    cairo_fill(cr);

    Color bg = darkBg ? Color::fromHex(0x2D385B, 0.92f) : Color{1, 1, 1, 0.92f};
    if (hovered) bg = lerpColor(bg, Color::fromHex(0xFF4757), 0.12f);
    cairo_arc(cr, cx, cy, r, 0, 2.0 * PI);
    setSourceColor(cr, bg);
    cairo_fill(cr);

    Color fg = darkBg ? Color{1, 1, 1, 0.95f} : Color::fromHex(0x2F3640);
    setSourceColor(cr, fg);
    cairo_set_line_width(cr, 2.5);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);

    if (iconKind == 0) {
        cairo_arc(cr, cx, cy, size * 0.22, -PI * 0.35, PI * 1.35);
        cairo_stroke(cr);
        double ax = cx + std::cos(-PI * 0.35) * size * 0.22;
        double ay = cy + std::sin(-PI * 0.35) * size * 0.22;
        cairo_move_to(cr, ax - 5, ay - 2);
        cairo_line_to(cr, ax, ay + 2);
        cairo_line_to(cr, ax + 4, ay - 4);
        cairo_stroke(cr);
    } else if (iconKind == 1) {
        cairo_move_to(cr, cx - 7, cy - 3);
        cairo_line_to(cr, cx - 3, cy - 3);
        cairo_line_to(cr, cx + 2, cy - 7);
        cairo_line_to(cr, cx + 2, cy + 7);
        cairo_line_to(cr, cx - 3, cy + 3);
        cairo_line_to(cr, cx - 7, cy + 3);
        cairo_close_path(cr);
        cairo_fill(cr);
        if (active) {
            setSourceColor(cr, Color::fromHex(0xFF4757));
            cairo_move_to(cr, cx + 5, cy - 4);
            cairo_line_to(cr, cx + 11, cy + 4);
            cairo_move_to(cr, cx + 11, cy - 4);
            cairo_line_to(cr, cx + 5, cy + 4);
            cairo_stroke(cr);
        } else {
            cairo_arc(cr, cx + 2, cy, 6.0, -0.6, 0.6);
            cairo_stroke(cr);
            cairo_arc(cr, cx + 2, cy, 10.0, -0.55, 0.55);
            cairo_stroke(cr);
        }
    } else if (iconKind == 2) {
        cairo_arc(cr, cx, cy - 5, 4.5, 0, 2 * PI);
        cairo_fill(cr);
        cairo_arc(cr, cx, cy + 9, 8.5, PI * 1.12, PI * 1.88);
        cairo_stroke(cr);
    } else if (iconKind == 3) {
        for (int gx = 0; gx < 2; ++gx) {
            for (int gy = 0; gy < 2; ++gy) {
                drawRoundedRect(cr, cx - 8 + gx * 9.5, cy - 8 + gy * 9.5, 6.5, 6.5, 1.8);
                cairo_fill(cr);
            }
        }
    } else if (iconKind == 4) {
        drawRoundedRect(cr, cx - 6.5, cy - 7.5, 4.5, 15.0, 2.0);
        cairo_fill(cr);
        drawRoundedRect(cr, cx + 2.0, cy - 7.5, 4.5, 15.0, 2.0);
        cairo_fill(cr);
    }
}

void GameRenderer::drawSkinCharacter(cairo_t* cr, const SkinDef& skin, float radius,
                                     float morph, float angle, float squashX, float squashY,
                                     float legSwing, float scarfPhase, float simTime,
                                     Vec2 velDir, bool isPreview) {
    Color body = skin.bodyColor;
    Color accent = skin.accentColor;
    if (skin.patternStyle == PatternStyle::RainbowCycle) {
        body = hsvToRgb(std::fmod(simTime * 0.45f, 1.0f), 0.78f, 0.96f);
        accent = hsvToRgb(std::fmod(simTime * 0.45f + 0.35f, 1.0f), 0.85f, 1.0f);
    }

    cairo_save(cr);

    // Aura / Glow pattern effects behind character
    if (skin.patternStyle == PatternStyle::FlameAura) {
        for (int i = 0; i < 3; ++i) {
            float p = 1.0f + 0.16f * i + 0.08f * std::sin(simTime * 11.0f + i * 2.1f);
            cairo_arc(cr, 0, 0, radius * p, 0, 2 * PI);
            setSourceColor(cr, accent.withAlpha(0.22f - i * 0.05f));
            cairo_fill(cr);
        }
    } else if (skin.patternStyle == PatternStyle::NeonGlow) {
        for (int i = 0; i < 2; ++i) {
            float p = 1.18f + 0.22f * i;
            cairo_arc(cr, 0, 0, radius * p, 0, 2 * PI);
            setSourceColor(cr, accent.withAlpha(0.18f - i * 0.07f));
            cairo_fill(cr);
        }
    }

    // Ninja headband trailing tails (drawn behind body)
    if (skin.hatStyle == HatStyle::NinjaHeadband) {
        float tailDirX = isPreview ? -1.0f : -velDir.x;
        float tailDirY = isPreview ? 0.2f : -velDir.y;
        float len = std::hypot(tailDirX, tailDirY);
        if (len < 0.01f) { tailDirX = -1.0f; tailDirY = 0.0f; }
        else { tailDirX /= len; tailDirY /= len; }

        cairo_save(cr);
        setSourceColor(cr, accent);
        cairo_set_line_width(cr, radius * 0.24f);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        for (int t = 0; t < 2; ++t) {
            float spread = (t == 0 ? -0.25f : 0.28f);
            float w1 = std::sin(scarfPhase + t * 1.4f) * radius * 0.28f;
            float w2 = std::cos(scarfPhase * 1.2f + t) * radius * 0.35f;
            float bx = tailDirX * radius * 0.5f;
            float by = tailDirY * radius * 0.5f - radius * 0.15f;
            float ex = bx + (tailDirX * std::cos(spread) - tailDirY * std::sin(spread)) * radius * 1.45f;
            float ey = by + (tailDirX * std::sin(spread) + tailDirY * std::cos(spread)) * radius * 1.45f;
            cairo_move_to(cr, bx, by);
            cairo_curve_to(cr,
                bx + tailDirX * radius * 0.6f, by + w1,
                ex - tailDirX * radius * 0.3f, ey + w2,
                ex, ey + w1 * 0.5f);
            cairo_stroke(cr);
        }
        cairo_restore(cr);
    }

    if (morph < 0.12f) {
        // Curled acrobatic ball mode
        cairo_rotate(cr, angle);
        cairo_scale(cr, squashX, squashY);

        cairo_arc(cr, 0, 0, radius, 0, 2 * PI);
        setSourceColor(cr, body);
        cairo_fill(cr);

        if (skin.patternStyle == PatternStyle::Stripes) {
            cairo_save(cr);
            cairo_arc(cr, 0, 0, radius, 0, 2 * PI);
            cairo_clip(cr);
            setSourceColor(cr, accent.withAlpha(0.72f));
            for (int s = -1; s <= 1; ++s) {
                cairo_rectangle(cr, -radius * 1.1f, s * radius * 0.55f - radius * 0.12f, radius * 2.2f, radius * 0.24f);
                cairo_fill(cr);
            }
            cairo_restore(cr);
        } else if (skin.patternStyle == PatternStyle::SpiderWeb) {
            setSourceColor(cr, accent);
            cairo_set_line_width(cr, 2.2);
            cairo_arc(cr, 0, 0, radius * 0.62f, 0, 2 * PI);
            cairo_stroke(cr);
            cairo_move_to(cr, -radius * 0.85f, 0);
            cairo_line_to(cr, radius * 0.85f, 0);
            cairo_move_to(cr, 0, -radius * 0.85f);
            cairo_line_to(cr, 0, radius * 0.85f);
            cairo_stroke(cr);
        }

        // Crisp subtle rim
        cairo_arc(cr, 0, 0, radius, 0, 2 * PI);
        setSourceColor(cr, Color{0, 0, 0, 0.14f});
        cairo_set_line_width(cr, 2.0);
        cairo_stroke(cr);

        if (skin.hatStyle == HatStyle::NinjaHeadband) {
            setSourceColor(cr, accent);
            drawRoundedRect(cr, -radius * 0.94f, -radius * 0.42f, radius * 1.88f, radius * 0.34f, radius * 0.15f);
            cairo_fill(cr);
        }

        drawEyesHelper(cr, skin.eyeStyle, 0.0f, 0.0f, radius, skin.eyeColor, accent, body);

        if (skin.hatStyle != HatStyle::None && skin.hatStyle != HatStyle::NinjaHeadband) {
            drawHatHelper(cr, skin.hatStyle, 0.0f, -radius * 0.92f, radius, body, accent);
        }
    } else {
        // Extended articulated swinging stickman!
        float m = morph;
        cairo_rotate(cr, angle);

        float limbW = radius * (0.34f + 0.12f * (1.0f - m));
        float torsoLen = radius * 1.15f * m;
        float legLen = radius * 1.05f * m;
        float armLen = radius * 1.25f * m;
        float headR = radius * (1.0f - 0.36f * m);
        float headY = -torsoLen * 0.58f;

        setSourceColor(cr, body);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
        cairo_set_line_width(cr, limbW);

        float hipY = torsoLen * 0.45f;
        cairo_move_to(cr, 0, headY + headR * 0.35f);
        cairo_line_to(cr, 0, hipY);
        cairo_stroke(cr);

        if (skin.patternStyle == PatternStyle::Stripes) {
            setSourceColor(cr, accent);
            cairo_set_line_width(cr, limbW * 0.42f);
            cairo_move_to(cr, 0, headY + headR * 0.6f);
            cairo_line_to(cr, 0, hipY * 0.8f);
            cairo_stroke(cr);
            setSourceColor(cr, body);
            cairo_set_line_width(cr, limbW);
        }

        float sw = legSwing;
        for (int leg = -1; leg <= 1; leg += 2) {
            float a1 = 0.28f * leg - sw * 0.65f;
            float kx = std::sin(a1) * legLen * 0.55f - radius * 0.18f * m;
            float ky = hipY + std::cos(a1) * legLen * 0.55f;
            float fx = kx - radius * 0.34f * m + leg * 0.18f * radius;
            float fy = ky + legLen * 0.52f;
            cairo_move_to(cr, 0, hipY);
            cairo_line_to(cr, kx, ky);
            cairo_line_to(cr, fx, fy);
            cairo_stroke(cr);
        }

        float shY = headY + headR * 0.72f;
        cairo_move_to(cr, 0, shY);
        cairo_line_to(cr, 0, shY - armLen);
        cairo_stroke(cr);

        cairo_move_to(cr, 0, shY);
        cairo_line_to(cr, -radius * 0.75f * m, shY + radius * 0.45f * m);
        cairo_stroke(cr);

        // Head
        cairo_arc(cr, 0, headY, headR, 0, 2 * PI);
        setSourceColor(cr, body);
        cairo_fill(cr);

        if (skin.patternStyle == PatternStyle::SpiderWeb) {
            setSourceColor(cr, accent);
            cairo_set_line_width(cr, 1.5);
            cairo_arc(cr, 0, headY, headR * 0.6f, 0, 2 * PI);
            cairo_stroke(cr);
        }

        if (skin.hatStyle == HatStyle::NinjaHeadband) {
            setSourceColor(cr, accent);
            drawRoundedRect(cr, -headR * 0.94f, headY - headR * 0.42f, headR * 1.88f, headR * 0.34f, headR * 0.15f);
            cairo_fill(cr);
        }

        drawEyesHelper(cr, skin.eyeStyle, 0.0f, headY, headR, skin.eyeColor, accent, body);

        if (skin.hatStyle != HatStyle::None && skin.hatStyle != HatStyle::NinjaHeadband) {
            drawHatHelper(cr, skin.hatStyle, 0.0f, headY - headR * 0.92f, headR, body, accent);
        }
    }

    cairo_restore(cr);
}

void GameRenderer::drawWorld(cairo_t* cr, int width, int height, const GameWorld& world, const SaveData& save) {
    const LevelDef& lvl = world.level();
    const Player& pl = world.player();
    const Camera& cam = world.camera();
    const ThemePalette& pal = getPalette(lvl.themeIndex);
    SkinDef skin = getActiveSkin(save);

    // 1. Sky vertical gradient
    cairo_pattern_t* skyGrad = cairo_pattern_create_linear(0, 0, 0, height);
    cairo_pattern_add_color_stop_rgba(skyGrad, 0.0, pal.skyTop.r, pal.skyTop.g, pal.skyTop.b, 1.0);
    cairo_pattern_add_color_stop_rgba(skyGrad, 1.0, pal.skyBottom.r, pal.skyBottom.g, pal.skyBottom.b, 1.0);
    cairo_set_source(cr, skyGrad);
    cairo_rectangle(cr, 0, 0, width, height);
    cairo_fill(cr);
    cairo_pattern_destroy(skyGrad);

    // 2. Parallax geometric background hills
    cairo_save(cr);
    setSourceColor(cr, pal.parallaxAccent.withAlpha(0.55f));
    float paraShift = cam.pos.x * 0.16f;
    cairo_move_to(cr, 0, height);
    for (int px = 0; px <= width + 16; px += 16) {
        double wx = px + paraShift;
        double hy = height * 0.76
                  + std::sin(wx * 0.0042) * 38.0
                  + std::cos(wx * 0.0095) * 18.0;
        cairo_line_to(cr, px, hy);
    }
    cairo_line_to(cr, width + 16, height);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_restore(cr);

    // Subtle large level watermark in sky
    if (!lvl.isEndless && lvl.number > 0) {
        double wmSize = (lvl.number >= 100) ? 165.0 : 210.0;
        drawText(cr, std::to_string(lvl.number), width * 0.5, height * 0.44, wmSize, pal.watermarkColor, true, true);
    }

    // Apply world camera transform
    cairo_save(cr);
    float shakeX = (cam.shake > 0.01f) ? std::sin(world.simTime() * 68.0f) * cam.shake : 0.0f;
    float shakeY = (cam.shake > 0.01f) ? std::cos(world.simTime() * 83.0f) * cam.shake : 0.0f;
    cairo_translate(cr, width * 0.5 + shakeX, height * 0.52 + shakeY);
    cairo_scale(cr, cam.zoom, cam.zoom);
    cairo_translate(cr, -cam.pos.x, -cam.pos.y);

    // Frustum X-culling bounds in world coordinates
    float halfSpanX = (width / std::max(0.25f, cam.zoom)) * 0.6f + 260.0f;
    float minVisX = cam.pos.x - halfSpanX;
    float maxVisX = cam.pos.x + halfSpanX;

    // 3. Finish line
    if (!lvl.isEndless && lvl.finishX >= minVisX && lvl.finishX <= maxVisX) {
        float fx = lvl.finishX;
        float topY = -520.0f;
        float botY = lvl.deathY + 200.0f;

        cairo_pattern_t* beam = cairo_pattern_create_linear(fx - 36, 0, fx + 36, 0);
        cairo_pattern_add_color_stop_rgba(beam, 0.0, 0.18, 0.84, 0.45, 0.0);
        cairo_pattern_add_color_stop_rgba(beam, 0.5, 0.18, 0.84, 0.45, 0.22);
        cairo_pattern_add_color_stop_rgba(beam, 1.0, 0.18, 0.84, 0.45, 0.0);
        cairo_set_source(cr, beam);
        cairo_rectangle(cr, fx - 36, topY, 72, botY - topY);
        cairo_fill(cr);
        cairo_pattern_destroy(beam);

        const int sq = 18;
        int rows = static_cast<int>((botY - topY) / sq);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < 2; ++c) {
                bool dark = ((r + c) % 2 == 0);
                setSourceColor(cr, dark ? Color::fromHex(0x2F3640, 0.88f) : Color{1, 1, 1, 0.92f});
                cairo_rectangle(cr, fx - sq + c * sq, topY + r * sq, sq, sq);
                cairo_fill(cr);
            }
        }

        drawRoundedRect(cr, fx - 54, -290, 108, 34, 17);
        setSourceColor(cr, Color::fromHex(0x2ED573));
        cairo_fill(cr);
        drawText(cr, "FINISH", fx, -273, 15.0, Color{1, 1, 1, 1}, true, true);
    }

    // 4. Bouncy Pads
    for (const auto& pad : lvl.pads) {
        if (pad.pos.x + pad.halfW < minVisX || pad.pos.x - pad.halfW > maxVisX) continue;
        cairo_save(cr);
        cairo_translate(cr, pad.pos.x, pad.pos.y);
        cairo_rotate(cr, pad.angle);
        float squish = 1.0f + pad.bounceAnim * 0.22f;
        float flatten = 1.0f - pad.bounceAnim * 0.28f;
        cairo_scale(cr, squish, flatten);

        drawRoundedRect(cr, -pad.halfW, -pad.halfH + 6, pad.halfW * 2, pad.halfH * 2, pad.halfH);
        setSourceColor(cr, Color{0, 0, 0, 0.15f});
        cairo_fill(cr);

        drawRoundedRect(cr, -pad.halfW, -pad.halfH, pad.halfW * 2, pad.halfH * 2, pad.halfH);
        setSourceColor(cr, pad.color);
        cairo_fill(cr);

        drawRoundedRect(cr, -pad.halfW + 10, -pad.halfH + 3, pad.halfW * 2 - 20, pad.halfH * 0.55, pad.halfH * 0.3);
        setSourceColor(cr, Color{1, 1, 1, 0.32f});
        cairo_fill(cr);

        cairo_restore(cr);
    }

    // 5. Moving hook dashed tracks
    for (const auto& h : lvl.hooks) {
        if (!h.moving) continue;
        if (h.basePos.x + h.moveAmp < minVisX || h.basePos.x - h.moveAmp > maxVisX) continue;
        Vec2 a = h.basePos - h.moveAxis * h.moveAmp;
        Vec2 b = h.basePos + h.moveAxis * h.moveAmp;
        cairo_save(cr);
        double dashes[] = {7.0, 7.0};
        cairo_set_dash(cr, dashes, 2, 0.0);
        cairo_set_line_width(cr, 3.0);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        setSourceColor(cr, pal.hookRing.withAlpha(0.32f));
        cairo_move_to(cr, a.x, a.y);
        cairo_line_to(cr, b.x, b.y);
        cairo_stroke(cr);
        cairo_restore(cr);
    }

    // 6. Rope
    if (pl.hooked && pl.hookIndex >= 0 && pl.hookIndex < static_cast<int>(lvl.hooks.size())) {
        const Vec2& hp = lvl.hooks[pl.hookIndex].pos;
        Vec2 dir = (hp - pl.pos).norm();
        Vec2 handPos = pl.pos + dir * (pl.radius * 0.9f);

        cairo_save(cr);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_width(cr, 5.2);
        setSourceColor(cr, Color{0, 0, 0, 0.10f});
        cairo_move_to(cr, hp.x, hp.y + 3);
        cairo_line_to(cr, handPos.x, handPos.y + 3);
        cairo_stroke(cr);

        cairo_set_line_width(cr, 3.8);
        setSourceColor(cr, pal.darkMode ? Color::fromHex(0xDFE6E9) : Color::fromHex(0x2F3640));
        cairo_move_to(cr, hp.x, hp.y);
        cairo_line_to(cr, handPos.x, handPos.y);
        cairo_stroke(cr);
        cairo_restore(cr);
    }

    // 7. Hooks
    for (int i = 0; i < static_cast<int>(lvl.hooks.size()); ++i) {
        const auto& h = lvl.hooks[i];
        bool isActive = (pl.hooked && pl.hookIndex == i);
        bool isTarget = (!pl.hooked && pl.targetHookIndex == i);
        if (!isActive && (h.pos.x < minVisX || h.pos.x > maxVisX)) continue;

        if (isTarget) {
            cairo_save(cr);
            cairo_translate(cr, h.pos.x, h.pos.y);
            cairo_rotate(cr, world.simTime() * 1.9);
            double dashes[] = {9.0, 7.0};
            cairo_set_dash(cr, dashes, 2, 0.0);
            cairo_set_line_width(cr, 3.2);
            setSourceColor(cr, pal.hookActive.withAlpha(0.75f));
            cairo_arc(cr, 0, 0, h.radius + 13.0f + std::sin(world.simTime() * 6.0f) * 2.0f, 0, 2 * PI);
            cairo_stroke(cr);
            cairo_restore(cr);
        }

        if (h.grabPulse > 0.01f) {
            cairo_arc(cr, h.pos.x, h.pos.y, h.radius + (1.0f - h.grabPulse) * 32.0f, 0, 2 * PI);
            setSourceColor(cr, pal.hookActive.withAlpha(h.grabPulse * 0.55f));
            cairo_set_line_width(cr, 4.0);
            cairo_stroke(cr);
        }

        cairo_arc(cr, h.pos.x, h.pos.y + 3.0f, h.radius + 2.0f, 0, 2 * PI);
        setSourceColor(cr, Color{0, 0, 0, 0.14f});
        cairo_fill(cr);

        cairo_arc(cr, h.pos.x, h.pos.y, h.radius, 0, 2 * PI);
        setSourceColor(cr, isActive ? pal.hookActive : pal.hookRing);
        cairo_fill(cr);

        cairo_arc(cr, h.pos.x, h.pos.y, h.radius * 0.52f, 0, 2 * PI);
        setSourceColor(cr, isActive ? Color{1, 1, 1, 1} : pal.hookCore);
        cairo_fill(cr);

        if (isActive) {
            cairo_arc(cr, h.pos.x, h.pos.y, h.radius * 0.25f, 0, 2 * PI);
            setSourceColor(cr, pal.hookActive);
            cairo_fill(cr);
        }
    }

    // 8. Smooth Tapered Motion Trail Ribbon
    if (pl.trail.size() >= 3) {
        std::vector<Vec2> leftPts;
        std::vector<Vec2> rightPts;
        leftPts.reserve(pl.trail.size());
        rightPts.reserve(pl.trail.size());
        for (size_t i = 0; i < pl.trail.size(); ++i) {
            Vec2 tan;
            if (i == 0) tan = (pl.trail[1].pos - pl.trail[0].pos).norm();
            else if (i + 1 == pl.trail.size()) tan = (pl.trail[i].pos - pl.trail[i - 1].pos).norm();
            else tan = (pl.trail[i + 1].pos - pl.trail[i - 1].pos).norm();
            if (tan.lenSq() < 1e-6f) tan = {1.0f, 0.0f};
            Vec2 n = tan.perp();
            float t0 = 1.0f - std::clamp(pl.trail[i].age / 0.34f, 0.0f, 1.0f);
            float halfW = pl.radius * 0.52f * t0 * t0;
            leftPts.push_back(pl.trail[i].pos + n * halfW);
            rightPts.push_back(pl.trail[i].pos - n * halfW);
        }

        bool isRainbow = skin.rainbowTrail || (skin.patternStyle == PatternStyle::RainbowCycle);
        Color tc = isRainbow
            ? hsvToRgb(std::fmod(world.simTime() * 0.55f, 1.0f), 0.8f, 1.0f)
            : skin.trailColor;
        cairo_pattern_t* pat = cairo_pattern_create_linear(
            pl.trail.front().pos.x, pl.trail.front().pos.y,
            pl.trail.back().pos.x, pl.trail.back().pos.y
        );
        cairo_pattern_add_color_stop_rgba(pat, 0.0, tc.r, tc.g, tc.b, 0.0);
        if (isRainbow) {
            Color tcMid = hsvToRgb(std::fmod(world.simTime() * 0.55f + 0.33f, 1.0f), 0.85f, 1.0f);
            cairo_pattern_add_color_stop_rgba(pat, 0.55, tcMid.r, tcMid.g, tcMid.b, 0.30);
        }
        cairo_pattern_add_color_stop_rgba(pat, 1.0, tc.r, tc.g, tc.b, 0.44);

        cairo_new_path(cr);
        cairo_move_to(cr, leftPts[0].x, leftPts[0].y);
        for (size_t i = 1; i < leftPts.size(); ++i) {
            cairo_line_to(cr, leftPts[i].x, leftPts[i].y);
        }
        for (size_t i = rightPts.size(); i-- > 0;) {
            cairo_line_to(cr, rightPts[i].x, rightPts[i].y);
        }
        cairo_close_path(cr);
        cairo_set_source(cr, pat);
        cairo_fill(cr);
        cairo_pattern_destroy(pat);
    }

    // 9. Particles & Confetti
    for (const auto& p : world.particles()) {
        float alpha = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        if (p.isRing) {
            float rad = 14.0f + (1.0f - alpha) * p.size;
            cairo_arc(cr, p.pos.x, p.pos.y, rad, 0, 2 * PI);
            setSourceColor(cr, p.color.withAlpha(alpha * 0.7f));
            cairo_set_line_width(cr, 3.5);
            cairo_stroke(cr);
        } else if (p.isConfetti) {
            cairo_save(cr);
            cairo_translate(cr, p.pos.x, p.pos.y);
            cairo_rotate(cr, p.rot);
            setSourceColor(cr, p.color.withAlpha(alpha));
            cairo_rectangle(cr, -p.size * 0.6, -p.size * 0.35, p.size * 1.2, p.size * 0.7);
            cairo_fill(cr);
            cairo_restore(cr);
        } else {
            cairo_arc(cr, p.pos.x, p.pos.y, p.size * alpha, 0, 2 * PI);
            setSourceColor(cr, p.color.withAlpha(alpha * 0.85f));
            cairo_fill(cr);
        }
    }

    // 10. Player Stickman
    if (pl.pos.y < lvl.deathY + 180.0f) {
        cairo_save(cr);
        cairo_translate(cr, pl.pos.x, pl.pos.y);
        Vec2 vDir = pl.vel.norm();
        if (vDir.lenSq() < 0.01f) vDir = {1.0f, 0.0f};
        drawSkinCharacter(cr, skin, pl.radius, pl.morph, pl.ballAngle,
                          pl.squashX, pl.squashY, pl.legSwing, pl.scarfPhase,
                          world.simTime(), vDir, false);
        cairo_restore(cr);
    }

    cairo_restore(cr);
}

void GameRenderer::drawHud(cairo_t* cr, int width, int height, const GameWorld& world, const SaveData& save, float mx, float my) {
    const LevelDef& lvl = world.level();
    const ThemePalette& pal = getPalette(lvl.themeIndex);

    float pillW = 340.0f;
    float pillH = 44.0f;
    float pillX = (width - pillW) * 0.5f;
    float pillY = 18.0f;

    drawRoundedRect(cr, pillX, pillY + 3, pillW, pillH, 22);
    setSourceColor(cr, Color{0, 0, 0, 0.12f});
    cairo_fill(cr);

    Color cardBg = pal.darkMode ? Color::fromHex(0x2D385B, 0.92f) : Color{1, 1, 1, 0.92f};
    Color textCol = pal.darkMode ? Color{1, 1, 1, 0.96f} : Color::fromHex(0x2F3640);
    drawRoundedRect(cr, pillX, pillY, pillW, pillH, 22);
    setSourceColor(cr, cardBg);
    cairo_fill(cr);

    if (lvl.isEndless) {
        int m = world.endlessMeters();
        int best = std::max(save.endlessBestMeters, m);
        std::string txt = "ENDLESS   " + std::to_string(m) + "m   BEST " + std::to_string(best) + "m";
        drawText(cr, txt, width * 0.5, pillY + pillH * 0.5, 15.0, textCol, true, true);
    } else {
        std::string lbl = "LEVEL " + std::to_string(lvl.number);
        drawText(cr, lbl, pillX + 18, pillY + pillH * 0.5 - 1, 14.5, textCol, true, false);

        std::string tier = getDifficultyTierName(lvl.number);
        float barX = pillX + 114.0f;
        float barW = pillW - 196.0f;
        float barH = 10.0f;
        float barY = pillY + (pillH - barH) * 0.5f;

        drawRoundedRect(cr, barX, barY, barW, barH, 5);
        setSourceColor(cr, pal.darkMode ? Color::fromHex(0x161D35) : Color::fromHex(0xE1E8EE));
        cairo_fill(cr);

        float prog = world.progress01();
        if (prog > 0.01f) {
            drawRoundedRect(cr, barX, barY, std::max(10.0f, barW * prog), barH, 5);
            setSourceColor(cr, Color::fromHex(0xFF4757));
            cairo_fill(cr);
        }
        drawText(cr, tier, pillX + pillW - 44.0f, pillY + pillH * 0.5, 10.5, Color::fromHex(0xFF4757), true, true);
    }

    float btnSize = 40.0f;
    float gap = 10.0f;
    float startX = width - 22.0f - (btnSize * 5 + gap * 4);
    float by = 20.0f;
    drawIconButton(cr, startX + (btnSize + gap) * 0, by, btnSize, 0, false, pal.darkMode, mx, my, UiAction::Restart);
    drawIconButton(cr, startX + (btnSize + gap) * 1, by, btnSize, 1, save.muted, pal.darkMode, mx, my, UiAction::ToggleMute);
    drawIconButton(cr, startX + (btnSize + gap) * 2, by, btnSize, 2, false, pal.darkMode, mx, my, UiAction::OpenSkins);
    drawIconButton(cr, startX + (btnSize + gap) * 3, by, btnSize, 3, false, pal.darkMode, mx, my, UiAction::OpenLevels);
    drawIconButton(cr, startX + (btnSize + gap) * 4, by, btnSize, 4, false, pal.darkMode, mx, my, UiAction::PauseGame);

    if (!lvl.isEndless && lvl.number == 1 && !world.player().hasEverHooked) {
        float pulse = 0.85f + 0.15f * std::sin(world.simTime() * 4.5f);
        float hw = 370.0f;
        float hh = 42.0f;
        float hx = (width - hw) * 0.5f;
        float hy = height - 82.0f;
        drawRoundedRect(cr, hx, hy, hw, hh, 21);
        setSourceColor(cr, Color::fromHex(0x2F3640, 0.82f * pulse));
        cairo_fill(cr);
        drawText(cr, "HOLD SPACE OR LEFT CLICK TO SWING", width * 0.5, hy + hh * 0.5, 14.5, Color{1, 1, 1, pulse}, true, true);
    }
}

void GameRenderer::drawTitleOverlay(cairo_t* cr, int width, int height, const SaveData& save, float mx, float my, float simTime) {
    setSourceColor(cr, Color{0.96f, 0.98f, 1.0f, 0.24f});
    cairo_rectangle(cr, 0, 0, width, height);
    cairo_fill(cr);

    float cx = width * 0.5f;
    float cardW = 480.0f;
    float cardH = 408.0f;
    float cardX = cx - cardW * 0.5f;
    float cardY = height * 0.5f - cardH * 0.5f;

    drawRoundedRect(cr, cardX, cardY + 10, cardW, cardH, 28);
    setSourceColor(cr, Color{0, 0, 0, 0.14f});
    cairo_fill(cr);

    drawRoundedRect(cr, cardX, cardY, cardW, cardH, 28);
    setSourceColor(cr, Color{1, 1, 1, 0.94f});
    cairo_fill(cr);

    float emblemY = cardY + 56.0f;
    cairo_arc(cr, cx, emblemY - 18.0f, 9.0, 0, 2 * PI);
    setSourceColor(cr, Color::fromHex(0xFF4757));
    cairo_fill(cr);
    cairo_set_line_width(cr, 2.8);
    setSourceColor(cr, Color::fromHex(0x2F3640));
    cairo_move_to(cr, cx, emblemY - 9.0f);
    cairo_line_to(cr, cx + std::sin(simTime * 2.5f) * 18.0f, emblemY + 11.0f);
    cairo_stroke(cr);

    drawText(cr, "STICKMAN HOOK", cx, cardY + 106.0, 40.0, Color::fromHex(0x2F3640), true, true);
    drawText(cr, "INFINITE LEVELS  •  HOLD SPACE OR CLICK TO SWING", cx, cardY + 142.0, 13.0, Color::fromHex(0x747D8C), true, true);

    std::string playLabel = "PLAY LEVEL " + std::to_string(save.currentLevel);
    drawPillButton(cr, cx - 155.0f, cardY + 174.0f, 310.0f, 58.0f,
                   playLabel, Color::fromHex(0xFF4757), Color{1, 1, 1, 1},
                   21.0f, mx, my, UiAction::PlayCurrent);

    float rowY = cardY + 250.0f;
    drawPillButton(cr, cx - 155.0f, rowY, 148.0f, 46.0f,
                   "ENDLESS", Color::fromHex(0x1E90FF), Color{1, 1, 1, 1},
                   15.5f, mx, my, UiAction::PlayEndless);
    drawPillButton(cr, cx + 7.0f, rowY, 148.0f, 46.0f,
                   "LEVELS", Color::fromHex(0x2ED573), Color{1, 1, 1, 1},
                   15.5f, mx, my, UiAction::OpenLevels);

    float row2Y = cardY + 312.0f;
    drawPillButton(cr, cx - 155.0f, row2Y, 118.0f, 44.0f,
                   "SKINS", Color::fromHex(0x57606F), Color{1, 1, 1, 1},
                   14.5f, mx, my, UiAction::OpenSkins);
    drawPillButton(cr, cx - 27.0f, row2Y, 130.0f, 44.0f,
                   "SKIN MAKER", Color::fromHex(0xA55EEA), Color{1, 1, 1, 1},
                   13.5f, mx, my, UiAction::OpenSkinCreator);
    drawIconButton(cr, cx + 111.0f, row2Y + 1.0f, 44.0f, 1, save.muted, false, mx, my, UiAction::ToggleMute);
}

void GameRenderer::drawPauseOverlay(cairo_t* cr, int width, int height, const GameWorld& world, float mx, float my) {
    setSourceColor(cr, Color{0.08f, 0.11f, 0.18f, 0.48f});
    cairo_rectangle(cr, 0, 0, width, height);
    cairo_fill(cr);

    float cx = width * 0.5f;
    float cw = 360.0f;
    float ch = 360.0f;
    float x = cx - cw * 0.5f;
    float y = height * 0.5f - ch * 0.5f;

    drawRoundedRect(cr, x, y + 8, cw, ch, 24);
    setSourceColor(cr, Color{0, 0, 0, 0.2f});
    cairo_fill(cr);

    drawRoundedRect(cr, x, y, cw, ch, 24);
    setSourceColor(cr, Color{1, 1, 1, 0.97f});
    cairo_fill(cr);

    std::string sub = world.level().isEndless ? "ENDLESS MODE" : ("LEVEL " + std::to_string(world.level().number) + " - " + world.level().name);
    drawText(cr, "PAUSED", cx, y + 42.0, 28.0, Color::fromHex(0x2F3640), true, true);
    drawText(cr, sub, cx, y + 74.0, 14.0, Color::fromHex(0x747D8C), true, true);

    drawPillButton(cr, cx - 130, y + 102, 260, 48, "RESUME", Color::fromHex(0x2ED573), Color{1,1,1,1}, 17, mx, my, UiAction::Resume);
    drawPillButton(cr, cx - 130, y + 162, 260, 44, "RESTART", Color::fromHex(0x1E90FF), Color{1,1,1,1}, 16, mx, my, UiAction::Restart);
    drawPillButton(cr, cx - 130, y + 218, 124, 42, "LEVELS", Color::fromHex(0x57606F), Color{1,1,1,1}, 15, mx, my, UiAction::OpenLevels);
    drawPillButton(cr, cx + 6, y + 218, 124, 42, "SKINS", Color::fromHex(0xA55EEA), Color{1,1,1,1}, 15, mx, my, UiAction::OpenSkins);
    drawPillButton(cr, cx - 130, y + 276, 260, 42, "MAIN MENU", Color::fromHex(0xFF4757), Color{1,1,1,1}, 15, mx, my, UiAction::MainMenu);
}

void GameRenderer::drawCompleteOverlay(cairo_t* cr, int width, int height, const GameWorld& world, float mx, float my) {
    setSourceColor(cr, Color{0.08f, 0.11f, 0.18f, 0.30f});
    cairo_rectangle(cr, 0, 0, width, height);
    cairo_fill(cr);

    float cx = width * 0.5f;
    float cw = 420.0f;
    bool hasSkin = world.unlockedSkinNotification() >= 0;
    float ch = hasSkin ? 305.0f : 265.0f;
    float x = cx - cw * 0.5f;
    float y = height * 0.5f - ch * 0.5f;

    drawRoundedRect(cr, x, y + 8, cw, ch, 24);
    setSourceColor(cr, Color{0, 0, 0, 0.18f});
    cairo_fill(cr);

    drawRoundedRect(cr, x, y, cw, ch, 24);
    setSourceColor(cr, Color{1, 1, 1, 0.96f});
    cairo_fill(cr);

    std::string title = "LEVEL " + std::to_string(world.level().number) + " COMPLETE!";
    drawText(cr, title, cx, y + 48.0, 26.0, Color::fromHex(0x2ED573), true, true);

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << "TIME: " << world.levelTime() << "s  •  " << getDifficultyTierName(world.level().number);
    drawText(cr, oss.str(), cx, y + 86.0, 15.0, Color::fromHex(0x57606F), true, true);

    float btnY = y + 122.0f;
    if (hasSkin) {
        const auto& sk = getSkins()[world.unlockedSkinNotification()];
        drawRoundedRect(cr, cx - 150, y + 110, 300, 34, 17);
        setSourceColor(cr, Color::fromHex(0xFFA502, 0.18f));
        cairo_fill(cr);
        drawText(cr, "NEW SKIN UNLOCKED: " + sk.name, cx, y + 127.0, 13.5, Color::fromHex(0xE67E22), true, true);
        btnY = y + 162.0f;
    }

    std::string nextLbl = "NEXT: LEVEL " + std::to_string(world.level().number + 1);
    drawPillButton(cr, cx - 145, btnY, 290, 54, nextLbl, Color::fromHex(0xFF4757), Color{1,1,1,1}, 19, mx, my, UiAction::NextLevel);
    drawPillButton(cr, cx - 145, btnY + 66, 138, 42, "REPLAY", Color::fromHex(0x1E90FF), Color{1,1,1,1}, 14.5, mx, my, UiAction::Restart);
    drawPillButton(cr, cx + 7, btnY + 66, 138, 42, "MENU", Color::fromHex(0x57606F), Color{1,1,1,1}, 14.5, mx, my, UiAction::MainMenu);
}

void GameRenderer::drawFailedOverlay(cairo_t* cr, int width, int height, const GameWorld& world, const SaveData& save, float mx, float my) {
    setSourceColor(cr, Color{0.08f, 0.11f, 0.18f, 0.36f});
    cairo_rectangle(cr, 0, 0, width, height);
    cairo_fill(cr);

    float cx = width * 0.5f;
    float cw = 370.0f;
    float ch = 235.0f;
    float x = cx - cw * 0.5f;
    float y = height * 0.5f - ch * 0.5f;

    drawRoundedRect(cr, x, y + 8, cw, ch, 24);
    setSourceColor(cr, Color{0, 0, 0, 0.18f});
    cairo_fill(cr);

    drawRoundedRect(cr, x, y, cw, ch, 24);
    setSourceColor(cr, Color{1, 1, 1, 0.96f});
    cairo_fill(cr);

    if (world.level().isEndless) {
        int m = world.endlessMeters();
        int best = std::max(save.endlessBestMeters, m);
        drawText(cr, "ENDLESS: " + std::to_string(m) + "m", cx, y + 48.0, 26.0, Color::fromHex(0xFF4757), true, true);
        drawText(cr, "BEST DISTANCE: " + std::to_string(best) + "m", cx, y + 84.0, 15.0, Color::fromHex(0x57606F), true, true);
    } else {
        int pct = static_cast<int>(world.progress01() * 100.0f);
        drawText(cr, "SO CLOSE!", cx, y + 48.0, 28.0, Color::fromHex(0xFF4757), true, true);
        drawText(cr, std::to_string(pct) + "% OF LEVEL " + std::to_string(world.level().number), cx, y + 84.0, 15.0, Color::fromHex(0x57606F), true, true);
    }

    drawPillButton(cr, cx - 135, y + 114, 270, 52, "RETRY (SPACE)", Color::fromHex(0x2ED573), Color{1,1,1,1}, 18, mx, my, UiAction::Restart);
    drawPillButton(cr, cx - 135, y + 178, 270, 38, "MAIN MENU", Color::fromHex(0x747D8C), Color{1,1,1,1}, 14, mx, my, UiAction::MainMenu);
}

void GameRenderer::drawLevelSelectOverlay(cairo_t* cr, int width, int height, const SaveData& save, int page, float mx, float my) {
    setSourceColor(cr, Color{0.08f, 0.11f, 0.18f, 0.56f});
    cairo_rectangle(cr, 0, 0, width, height);
    cairo_fill(cr);

    int p = std::max(0, page);
    int startLvl = p * LEVELS_PER_PAGE + 1;
    int endLvl = startLvl + LEVELS_PER_PAGE - 1;

    float cx = width * 0.5f;
    float cw = 660.0f;
    float ch = 550.0f;
    float x = cx - cw * 0.5f;
    float y = height * 0.5f - ch * 0.5f;

    drawRoundedRect(cr, x, y + 8, cw, ch, 26);
    setSourceColor(cr, Color{0, 0, 0, 0.22f});
    cairo_fill(cr);

    drawRoundedRect(cr, x, y, cw, ch, 26);
    setSourceColor(cr, Color{1, 1, 1, 0.97f});
    cairo_fill(cr);

    drawText(cr, "INFINITE LEVELS", cx, y + 36.0, 23.0, Color::fromHex(0x2F3640), true, true);
    std::string sub = "LEVELS " + std::to_string(startLvl) + " - " + std::to_string(endLvl) + "  •  " + getDifficultyTierName(startLvl + 14);
    drawText(cr, sub, cx, y + 62.0, 12.5, Color::fromHex(0x747D8C), true, true);

    drawPillButton(cr, x + 22, y + 22, 90, 34, "BACK", Color::fromHex(0x747D8C), Color{1,1,1,1}, 13, mx, my, UiAction::CloseModal);
    drawPillButton(cr, x + cw - 142, y + 22, 120, 34, "UNLOCK +30", Color::fromHex(0xFFA502), Color{1,1,1,1}, 12.5, mx, my, UiAction::UnlockMoreLevels);

    const int cols = 6;
    const float cellW = 86.0f;
    const float cellH = 66.0f;
    const float gapX = 14.0f;
    const float gapY = 14.0f;
    float gridX = cx - (cols * cellW + (cols - 1) * gapX) * 0.5f;
    float gridY = y + 90.0f;

    for (int i = 0; i < LEVELS_PER_PAGE; ++i) {
        int lvlNum = startLvl + i;
        int col = i % cols;
        int row = i / cols;
        float bx = gridX + col * (cellW + gapX);
        float by = gridY + row * (cellH + gapY);

        bool unlocked = (lvlNum <= save.highestUnlocked);
        bool current = (lvlNum == save.currentLevel);
        auto it = save.bestTimes.find(lvlNum);
        bool cleared = (it != save.bestTimes.end() && it->second > 0.0f) || (lvlNum < save.highestUnlocked);
        bool hovered = unlocked && (mx >= bx && mx <= bx + cellW && my >= by && my <= by + cellH);

        if (unlocked) {
            addButton(bx, by, cellW, cellH, UiAction::SelectLevel, lvlNum);
        }

        Color bg = !unlocked ? Color::fromHex(0xDFE4EA)
                 : current ? Color::fromHex(0xFF4757)
                 : cleared ? Color::fromHex(0x2ED573)
                           : Color::fromHex(0x1E90FF);
        if (hovered) bg = lerpColor(bg, Color{1, 1, 1, 1}, 0.16f);

        drawRoundedRect(cr, bx, by + 3, cellW, cellH, 14);
        setSourceColor(cr, Color{0, 0, 0, 0.10f});
        cairo_fill(cr);

        drawRoundedRect(cr, bx, by, cellW, cellH, 14);
        setSourceColor(cr, bg);
        cairo_fill(cr);

        Color fg = unlocked ? Color{1, 1, 1, 1} : Color::fromHex(0xA4B0BE);
        double numSize = (lvlNum >= 1000) ? 17.5 : (lvlNum >= 100) ? 19.5 : 22.0;
        drawText(cr, std::to_string(lvlNum), bx + cellW * 0.5, by + cellH * 0.44, numSize, fg, true, true);
        drawText(cr, unlocked ? (cleared ? "DONE" : "PLAY") : "LOCKED",
                 bx + cellW * 0.5, by + cellH * 0.77, 10.0, fg.withAlpha(0.88f), true, true);
    }

    // Bottom pagination bar
    float footY = y + ch - 54.0f;
    if (p > 0) {
        drawPillButton(cr, cx - 220, footY, 130, 36, "< PREV 30", Color::fromHex(0x57606F), Color{1,1,1,1}, 13, mx, my, UiAction::LevelPagePrev);
    }
    drawText(cr, "PAGE " + std::to_string(p + 1) + "  (∞)", cx, footY + 18.0f, 14.0, Color::fromHex(0x57606F), true, true);
    drawPillButton(cr, cx + 90, footY, 130, 36, "NEXT 30 >", Color::fromHex(0x1E90FF), Color{1,1,1,1}, 13, mx, my, UiAction::LevelPageNext);
}

void GameRenderer::drawSkinsOverlay(cairo_t* cr, int width, int height, const SaveData& save, float mx, float my, float simTime) {
    setSourceColor(cr, Color{0.08f, 0.11f, 0.18f, 0.56f});
    cairo_rectangle(cr, 0, 0, width, height);
    cairo_fill(cr);

    float cx = width * 0.5f;
    float cw = 720.0f;
    float ch = 580.0f;
    float x = cx - cw * 0.5f;
    float y = height * 0.5f - ch * 0.5f;

    drawRoundedRect(cr, x, y + 8, cw, ch, 26);
    setSourceColor(cr, Color{0, 0, 0, 0.22f});
    cairo_fill(cr);

    drawRoundedRect(cr, x, y, cw, ch, 26);
    setSourceColor(cr, Color{1, 1, 1, 0.97f});
    cairo_fill(cr);

    drawText(cr, "CHARACTER SKINS", cx, y + 38.0, 24.0, Color::fromHex(0x2F3640), true, true);
    drawPillButton(cr, x + 22, y + 20, 92, 34, "BACK", Color::fromHex(0x747D8C), Color{1,1,1,1}, 13.5, mx, my, UiAction::CloseModal);
    drawPillButton(cr, x + cw - 178, y + 20, 156, 36, "+ SKIN MAKER", Color::fromHex(0xA55EEA), Color{1,1,1,1}, 13.0, mx, my, UiAction::OpenSkinCreator);

    // Built-in 10 skins (5x2)
    const auto& skins = getSkins();
    const int cols = 5;
    const float cellW = 120.0f;
    const float cellH = 128.0f;
    const float gapX = 14.0f;
    const float gapY = 12.0f;
    float gridX = cx - (cols * cellW + (cols - 1) * gapX) * 0.5f;
    float gridY = y + 76.0f;

    for (int i = 0; i < NUM_BUILTIN_SKINS; ++i) {
        const auto& sk = skins[i];
        int col = i % cols;
        int row = i / cols;
        float bx = gridX + col * (cellW + gapX);
        float by = gridY + row * (cellH + gapY);

        bool unlocked = isSkinUnlocked(save, i);
        bool selected = (save.selectedSkin == i);
        bool hovered = unlocked && (mx >= bx && mx <= bx + cellW && my >= by && my <= by + cellH);

        if (unlocked) {
            addButton(bx, by, cellW, cellH, UiAction::SelectSkin, i);
        }

        drawRoundedRect(cr, bx, by, cellW, cellH, 16);
        setSourceColor(cr, unlocked ? (hovered ? Color::fromHex(0xEDF4FB) : Color::fromHex(0xF5F8FA)) : Color::fromHex(0xECEFF2));
        cairo_fill(cr);

        if (selected) {
            drawRoundedRect(cr, bx, by, cellW, cellH, 16);
            setSourceColor(cr, Color::fromHex(0xFF4757));
            cairo_set_line_width(cr, 3.2);
            cairo_stroke(cr);
        }

        cairo_save(cr);
        cairo_translate(cr, bx + cellW * 0.5, by + 48.0);
        drawSkinCharacter(cr, sk, 20.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, simTime * 4.0f, simTime, {1.0f, 0.0f}, true);
        if (!unlocked) {
            cairo_arc(cr, 0, 0, 24.0, 0, 2 * PI);
            setSourceColor(cr, Color{0.85f, 0.87f, 0.90f, 0.65f});
            cairo_fill(cr);
        }
        cairo_restore(cr);

        drawText(cr, sk.name, bx + cellW * 0.5, by + 92.0, 11.2,
                 unlocked ? Color::fromHex(0x2F3640) : Color::fromHex(0x8395A7), true, true);

        std::string sub = selected ? "EQUIPPED"
                        : (unlocked ? "SELECT" : ("LVL " + std::to_string(sk.unlockLevel)));
        Color subCol = selected ? Color::fromHex(0xFF4757)
                     : (unlocked ? Color::fromHex(0x2ED573) : Color::fromHex(0xA4B0BE));
        drawText(cr, sub, bx + cellW * 0.5, by + 112.0, 10.2, subCol, true, true);
    }

    // Custom Skins Strip (5 slots)
    float custHeaderY = gridY + 2 * (cellH + gapY) + 14.0f;
    drawText(cr, "MY CUSTOM SKINS (" + std::to_string(save.customSkins.size()) + "/" + std::to_string(MAX_CUSTOM_SKINS) + ")",
             gridX, custHeaderY, 13.0, Color::fromHex(0x57606F), true, false);

    float custY = custHeaderY + 18.0f;
    float custH = 148.0f;
    for (int i = 0; i < MAX_CUSTOM_SKINS; ++i) {
        float bx = gridX + i * (cellW + gapX);
        float by = custY;
        if (i < static_cast<int>(save.customSkins.size())) {
            int skinId = NUM_BUILTIN_SKINS + i;
            SkinDef sk = customToSkinDef(save.customSkins[i], i);
            bool selected = (save.selectedSkin == skinId);
            bool hovered = (mx >= bx && mx <= bx + cellW && my >= by && my <= by + custH);

            addButton(bx, by, cellW, custH, UiAction::SelectSkin, skinId);

            drawRoundedRect(cr, bx, by, cellW, custH, 16);
            setSourceColor(cr, hovered ? Color::fromHex(0xEDF4FB) : Color::fromHex(0xF5F8FA));
            cairo_fill(cr);

            if (selected) {
                drawRoundedRect(cr, bx, by, cellW, custH, 16);
                setSourceColor(cr, Color::fromHex(0xFF4757));
                cairo_set_line_width(cr, 3.2);
                cairo_stroke(cr);
            }

            cairo_save(cr);
            cairo_translate(cr, bx + cellW * 0.5, by + 46.0);
            drawSkinCharacter(cr, sk, 20.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, simTime * 4.0f, simTime, {1.0f, 0.0f}, true);
            cairo_restore(cr);

            drawText(cr, sk.name, bx + cellW * 0.5, by + 88.0, 11.0, Color::fromHex(0x2F3640), true, true);
            drawPillButton(cr, bx + 16, by + 106, cellW - 32, 28, "EDIT", Color::fromHex(0x1E90FF), Color{1,1,1,1}, 11.0, mx, my, UiAction::EditCustomSkin, i);
        } else if (i == static_cast<int>(save.customSkins.size())) {
            addButton(bx, by, cellW, custH, UiAction::OpenSkinCreator, -1);
            bool hovered = (mx >= bx && mx <= bx + cellW && my >= by && my <= by + custH);
            drawRoundedRect(cr, bx, by, cellW, custH, 16);
            setSourceColor(cr, hovered ? Color::fromHex(0xF3E8FF) : Color::fromHex(0xF7F1FF));
            cairo_fill(cr);
            drawRoundedRect(cr, bx, by, cellW, custH, 16);
            setSourceColor(cr, Color::fromHex(0xA55EEA));
            cairo_set_line_width(cr, 2.2);
            cairo_stroke(cr);
            drawText(cr, "+", bx + cellW * 0.5, by + 56.0, 34.0, Color::fromHex(0xA55EEA), true, true);
            drawText(cr, "CREATE NEW", bx + cellW * 0.5, by + 104.0, 11.5, Color::fromHex(0xA55EEA), true, true);
        } else {
            drawRoundedRect(cr, bx, by, cellW, custH, 16);
            setSourceColor(cr, Color::fromHex(0xF1F2F6));
            cairo_fill(cr);
            drawText(cr, "EMPTY SLOT", bx + cellW * 0.5, by + custH * 0.5, 10.5, Color::fromHex(0xA4B0BE), true, true);
        }
    }
}

void GameRenderer::drawSkinCreatorOverlay(cairo_t* cr, int width, int height, const SaveData& save,
                                          const SkinCreatorState& creator, float mx, float my, float simTime) {
    setSourceColor(cr, Color{0.08f, 0.11f, 0.18f, 0.60f});
    cairo_rectangle(cr, 0, 0, width, height);
    cairo_fill(cr);

    float cx = width * 0.5f;
    float cw = 900.0f;
    float ch = 568.0f;
    float x = cx - cw * 0.5f;
    float y = height * 0.5f - ch * 0.5f;

    drawRoundedRect(cr, x, y + 10, cw, ch, 26);
    setSourceColor(cr, Color{0, 0, 0, 0.24f});
    cairo_fill(cr);

    drawRoundedRect(cr, x, y, cw, ch, 26);
    setSourceColor(cr, Color{1, 1, 1, 0.98f});
    cairo_fill(cr);

    // Header
    drawPillButton(cr, x + 22, y + 20, 88, 36, "BACK", Color::fromHex(0x747D8C), Color{1,1,1,1}, 13, mx, my, UiAction::CloseModal);
    std::string headerTitle = (creator.editingSlot >= 0) ? "EDIT CUSTOM SKIN" : "STICKMAN SKIN MAKER";
    drawText(cr, headerTitle, x + 292, y + 38, 21.0, Color::fromHex(0x2F3640), true, true);

    drawPillButton(cr, x + cw - 425, y + 20, 118, 36, "RANDOMIZE", Color::fromHex(0x1E90FF), Color{1,1,1,1}, 12.5, mx, my, UiAction::RandomizeCustomSkin);
    drawPillButton(cr, x + cw - 297, y + 20, 122, 36, "TEST SWING", Color::fromHex(0xFFA502), Color{1,1,1,1}, 12.5, mx, my, UiAction::TestCustomSkin);
    drawPillButton(cr, x + cw - 165, y + 20, 143, 36, "SAVE & EQUIP", Color::fromHex(0x2ED573), Color{1,1,1,1}, 13, mx, my, UiAction::SaveCustomSkin);

    // Left Preview Stage
    float stageX = x + 24.0f;
    float stageY = y + 76.0f;
    float stageW = 300.0f;
    float stageH = 382.0f;

    drawRoundedRect(cr, stageX, stageY, stageW, stageH, 22);
    cairo_pattern_t* stGrad = cairo_pattern_create_linear(0, stageY, 0, stageY + stageH);
    cairo_pattern_add_color_stop_rgb(stGrad, 0.0, 0.84, 0.93, 0.99);
    cairo_pattern_add_color_stop_rgb(stGrad, 1.0, 0.96, 0.98, 1.00);
    cairo_set_source(cr, stGrad);
    cairo_fill(cr);
    cairo_pattern_destroy(stGrad);

    SkinDef previewSkin = customToSkinDef(creator.draft, 0);

    // Live animated swinging preview at top of stage
    float hookX = stageX + stageW * 0.5f;
    float hookY = stageY + 46.0f;
    float swingAng = std::sin(simTime * 2.4f) * 0.62f;
    float ropeL = 128.0f;
    float stickX = hookX + std::sin(swingAng) * ropeL;
    float stickY = hookY + std::cos(swingAng) * ropeL;

    // Motion arc trail behind swinging stickman
    bool isRb = previewSkin.rainbowTrail || (previewSkin.patternStyle == PatternStyle::RainbowCycle);
    Color tCol = isRb ? hsvToRgb(std::fmod(simTime * 0.5f, 1.0f), 0.85f, 1.0f) : previewSkin.trailColor;
    cairo_save(cr);
    cairo_set_line_width(cr, 10.0);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    setSourceColor(cr, tCol.withAlpha(0.35f));
    float arcPrev = std::sin((simTime - 0.14f) * 2.4f) * 0.62f;
    cairo_move_to(cr, hookX + std::sin(arcPrev) * ropeL, hookY + std::cos(arcPrev) * ropeL);
    cairo_line_to(cr, stickX, stickY);
    cairo_stroke(cr);
    cairo_restore(cr);

    // Rope
    cairo_save(cr);
    cairo_set_line_width(cr, 3.6);
    setSourceColor(cr, Color::fromHex(0x2F3640));
    cairo_move_to(cr, hookX, hookY);
    cairo_line_to(cr, stickX, stickY - 22.0f);
    cairo_stroke(cr);
    cairo_restore(cr);

    // Coral Hook
    cairo_arc(cr, hookX, hookY, 13.0, 0, 2 * PI);
    setSourceColor(cr, Color::fromHex(0xFF4757));
    cairo_fill(cr);
    cairo_arc(cr, hookX, hookY, 6.5, 0, 2 * PI);
    setSourceColor(cr, Color{1, 1, 1, 1});
    cairo_fill(cr);

    // Swinging stickman
    cairo_save(cr);
    cairo_translate(cr, stickX, stickY);
    drawSkinCharacter(cr, previewSkin, 22.0f, 1.0f, -swingAng * 0.85f, 1.0f, 1.0f,
                      std::cos(simTime * 2.4f) * 0.45f, simTime * 7.0f, simTime,
                      {std::cos(swingAng), -std::sin(swingAng)}, true);
    cairo_restore(cr);

    drawText(cr, "SWINGING FORM", stageX + stageW * 0.5, stageY + 236, 10.5, Color::fromHex(0x747D8C), true, true);

    // Live spinning ball preview below
    cairo_save(cr);
    cairo_translate(cr, hookX, stageY + 305.0f);
    drawSkinCharacter(cr, previewSkin, 26.0f, 0.0f, std::sin(simTime * 1.4f) * 0.3f, 1.0f, 1.0f,
                      0.0f, simTime * 5.0f, simTime, {1.0f, 0.0f}, true);
    cairo_restore(cr);
    drawText(cr, "BALL FORM", stageX + stageW * 0.5, stageY + 356, 10.5, Color::fromHex(0x747D8C), true, true);

    // Skin Name Text Input Box below preview
    float nameX = stageX;
    float nameY = stageY + stageH + 14.0f;
    float nameW = stageW;
    float nameH = 44.0f;
    addButton(nameX, nameY, nameW, nameH, UiAction::FocusSkinName, 0);

    drawRoundedRect(cr, nameX, nameY, nameW, nameH, 12);
    setSourceColor(cr, creator.editingName ? Color::fromHex(0xFFFFFF) : Color::fromHex(0xF5F8FA));
    cairo_fill(cr);
    drawRoundedRect(cr, nameX, nameY, nameW, nameH, 12);
    setSourceColor(cr, creator.editingName ? Color::fromHex(0xA55EEA) : Color::fromHex(0xCED6E0));
    cairo_set_line_width(cr, creator.editingName ? 2.5 : 1.5);
    cairo_stroke(cr);

    drawText(cr, "NAME:", nameX + 16, nameY + nameH * 0.5, 11.5, Color::fromHex(0x747D8C), true, false);
    std::string shownName = creator.draft.name + (creator.editingName && std::fmod(simTime, 1.0f) < 0.5f ? "|" : "");
    drawText(cr, shownName, nameX + 74, nameY + nameH * 0.5, 15.0, Color::fromHex(0x2F3640), true, false);

    if (creator.editingSlot >= 0) {
        drawPillButton(cr, nameX, nameY + 52, nameW, 32, "DELETE CUSTOM SKIN", Color::fromHex(0xFF4757), Color{1,1,1,1}, 12, mx, my, UiAction::DeleteCustomSkin);
    } else if (static_cast<int>(save.customSkins.size()) >= MAX_CUSTOM_SKINS) {
        drawText(cr, "MAX 5 SLOTS REACHED (REPLACES SLOT 5)", nameX + nameW * 0.5, nameY + 66, 10.5, Color::fromHex(0xE67E22), true, true);
    }

    // Right Customization Panel
    float px = stageX + stageW + 28.0f;
    float py = stageY;
    float pw = cw - (px - x) - 26.0f;

    // 1. Color Target Tabs + Rainbow Trail toggle
    const char* targetLabels[4] = {"BODY", "ACCENT", "TRAIL", "EYES"};
    const Color targetCols[4] = {creator.draft.bodyColor, creator.draft.accentColor, creator.draft.trailColor, creator.draft.eyeColor};
    float tabW = 86.0f;
    float tabGap = 8.0f;
    for (int t = 0; t < 4; ++t) {
        float tx = px + t * (tabW + tabGap);
        bool active = (creator.colorTarget == t);
        addButton(tx, py, tabW, 36, UiAction::SelectColorTarget, t);
        drawRoundedRect(cr, tx, py, tabW, 36, 18);
        setSourceColor(cr, active ? Color::fromHex(0x2F3640) : Color::fromHex(0xEEF2F6));
        cairo_fill(cr);

        cairo_arc(cr, tx + 16, py + 18, 7.0, 0, 2 * PI);
        setSourceColor(cr, targetCols[t]);
        cairo_fill(cr);
        cairo_arc(cr, tx + 16, py + 18, 7.0, 0, 2 * PI);
        setSourceColor(cr, Color{0, 0, 0, 0.25f});
        cairo_set_line_width(cr, 1.2);
        cairo_stroke(cr);

        drawText(cr, targetLabels[t], tx + 52, py + 18, 11.0, active ? Color{1,1,1,1} : Color::fromHex(0x2F3640), true, true);
    }

    // Rainbow Trail toggle chip
    float rbX = px + 4 * (tabW + tabGap) + 6.0f;
    float rbW = pw - (rbX - px);
    drawPillButton(cr, rbX, py, rbW, 36,
                   creator.draft.rainbowTrail ? "RAINBOW: ON" : "RAINBOW: OFF",
                   creator.draft.rainbowTrail ? Color::fromHex(0x2ED573) : Color::fromHex(0xA4B0BE),
                   Color{1,1,1,1}, 11.0, mx, my, UiAction::ToggleRainbowTrail);

    // 2. Quick Color Swatch Grid (2 rows of 9)
    const auto& swatches = getCreatorSwatches();
    float swY = py + 50.0f;
    float swSize = 36.0f;
    float swGap = (pw - 9 * swSize) / 8.0f;
    for (int i = 0; i < 18; ++i) {
        int col = i % 9;
        int row = i / 9;
        float sx = px + col * (swSize + swGap);
        float sy = swY + row * (swSize + 8.0f);
        addButton(sx, sy, swSize, swSize, UiAction::SelectColorSwatch, i);

        Color sc = Color::fromHex(swatches[i]);
        bool hov = (mx >= sx && mx <= sx + swSize && my >= sy && my <= sy + swSize);
        drawRoundedRect(cr, sx, sy, swSize, swSize, 10);
        setSourceColor(cr, sc);
        cairo_fill(cr);

        drawRoundedRect(cr, sx, sy, swSize, swSize, 10);
        setSourceColor(cr, hov ? Color::fromHex(0x2F3640) : Color{0, 0, 0, 0.16f});
        cairo_set_line_width(cr, hov ? 2.5 : 1.2);
        cairo_stroke(cr);
    }

    // 3. Custom R / G / B Sliders
    Color activeCol = targetCols[std::clamp(creator.colorTarget, 0, 3)];
    float slBaseY = swY + 96.0f;
    const char* chNames[3] = {"R", "G", "B"};
    const float chVals[3] = {activeCol.r, activeCol.g, activeCol.b};
    const Color chCols[3] = {
        Color::fromHex(0xFF4757),
        Color::fromHex(0x2ED573),
        Color::fromHex(0x1E90FF)
    };

    for (int c = 0; c < 3; ++c) {
        float sy = slBaseY + c * 34.0f;
        drawText(cr, chNames[c], px + 8, sy + 11, 13.0, Color::fromHex(0x2F3640), true, true);

        float trX = px + 30.0f;
        float trW = pw - 86.0f;
        float trH = 12.0f;
        float trY = sy + 5.0f;
        sliders_.push_back({trX, trY, trW, trH, c});

        drawRoundedRect(cr, trX, trY, trW, trH, 6);
        setSourceColor(cr, Color::fromHex(0xE1E8EE));
        cairo_fill(cr);

        float val = std::clamp(chVals[c], 0.0f, 1.0f);
        drawRoundedRect(cr, trX, trY, std::max(12.0f, trW * val), trH, 6);
        setSourceColor(cr, chCols[c]);
        cairo_fill(cr);

        float kx = trX + trW * val;
        float ky = trY + trH * 0.5f;
        cairo_arc(cr, kx, ky + 1.5, 10.0, 0, 2 * PI);
        setSourceColor(cr, Color{0, 0, 0, 0.18f});
        cairo_fill(cr);
        cairo_arc(cr, kx, ky, 10.0, 0, 2 * PI);
        setSourceColor(cr, Color{1, 1, 1, 1});
        cairo_fill(cr);
        cairo_arc(cr, kx, ky, 10.0, 0, 2 * PI);
        setSourceColor(cr, chCols[c]);
        cairo_set_line_width(cr, 2.5);
        cairo_stroke(cr);

        int iv = static_cast<int>(std::lround(val * 255.0f));
        drawText(cr, std::to_string(iv), px + pw - 22, sy + 11, 13.0, Color::fromHex(0x57606F), true, true);
    }

    // 4. Style Pickers (< label >)
    float pickY = slBaseY + 118.0f;
    struct PickerRow {
        const char* label;
        std::string value;
        UiAction action;
    } rows[3] = {
        {"EYES", eyeStyleName(creator.draft.eyeStyle), UiAction::CycleEyeStyle},
        {"HAT / GEAR", hatStyleName(creator.draft.hatStyle), UiAction::CycleHatStyle},
        {"PATTERN / FX", patternStyleName(creator.draft.patternStyle), UiAction::CyclePatternStyle}
    };

    for (int r = 0; r < 3; ++r) {
        float ry = pickY + r * 54.0f;
        drawRoundedRect(cr, px, ry, pw, 44, 14);
        setSourceColor(cr, Color::fromHex(0xF5F8FA));
        cairo_fill(cr);

        drawText(cr, rows[r].label, px + 18, ry + 22, 12.5, Color::fromHex(0x57606F), true, false);

        float ctrlX = px + pw - 260.0f;
        drawPillButton(cr, ctrlX, ry + 6, 40, 32, "<", Color::fromHex(0x57606F), Color{1,1,1,1}, 14, mx, my, rows[r].action, -1);
        drawText(cr, rows[r].value, ctrlX + 124, ry + 22, 14.5, Color::fromHex(0x2F3640), true, true);
        drawPillButton(cr, px + pw - 48, ry + 6, 40, 32, ">", Color::fromHex(0x57606F), Color{1,1,1,1}, 14, mx, my, rows[r].action, +1);
    }
}

void GameRenderer::render(cairo_t* cr, int width, int height,
                          const GameWorld& world, const SaveData& save,
                          const SkinCreatorState& creator, int levelSelectPage,
                          float mouseX, float mouseY) {
    buttons_.clear();
    sliders_.clear();
    drawWorld(cr, width, height, world, save);

    switch (world.screen()) {
        case UiScreen::Title:
            drawTitleOverlay(cr, width, height, save, mouseX, mouseY, world.simTime());
            break;
        case UiScreen::Playing:
            drawHud(cr, width, height, world, save, mouseX, mouseY);
            break;
        case UiScreen::Paused:
            drawHud(cr, width, height, world, save, -100, -100);
            buttons_.clear();
            drawPauseOverlay(cr, width, height, world, mouseX, mouseY);
            break;
        case UiScreen::LevelComplete:
            drawHud(cr, width, height, world, save, -100, -100);
            buttons_.clear();
            drawCompleteOverlay(cr, width, height, world, mouseX, mouseY);
            break;
        case UiScreen::Failed:
            drawHud(cr, width, height, world, save, -100, -100);
            buttons_.clear();
            drawFailedOverlay(cr, width, height, world, save, mouseX, mouseY);
            break;
        case UiScreen::LevelSelect:
            drawLevelSelectOverlay(cr, width, height, save, levelSelectPage, mouseX, mouseY);
            break;
        case UiScreen::Skins:
            drawSkinsOverlay(cr, width, height, save, mouseX, mouseY, world.simTime());
            break;
        case UiScreen::SkinCreator:
            drawSkinCreatorOverlay(cr, width, height, save, creator, mouseX, mouseY, world.simTime());
            break;
    }
}

} // namespace sh
