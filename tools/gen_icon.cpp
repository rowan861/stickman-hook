#include <cairo/cairo.h>
#include <cmath>
#include <cstdio>

static void roundedRect(cairo_t* cr, double x, double y, double w, double h, double r) {
    constexpr double pi = 3.14159265358979323846;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -pi * 0.5, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, pi * 0.5);
    cairo_arc(cr, x + r, y + h - r, r, pi * 0.5, pi);
    cairo_arc(cr, x + r, y + r, r, pi, pi * 1.5);
    cairo_close_path(cr);
}

int main(int argc, char* argv[]) {
    const char* outPath = (argc > 1) ? argv[1] : "stickman-hook.png";
    const int S = 256;
    constexpr double pi = 3.14159265358979323846;

    cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, S, S);
    cairo_t* cr = cairo_create(surf);

    // Clear transparent
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    // Rounded app badge background with sky gradient
    roundedRect(cr, 12, 12, S - 24, S - 24, 54);
    cairo_clip(cr);

    cairo_pattern_t* grad = cairo_pattern_create_linear(0, 0, 0, S);
    cairo_pattern_add_color_stop_rgb(grad, 0.0, 0.25, 0.68, 0.98);
    cairo_pattern_add_color_stop_rgb(grad, 1.0, 0.78, 0.93, 1.00);
    cairo_set_source(cr, grad);
    cairo_paint(cr);
    cairo_pattern_destroy(grad);

    // Soft glowing arc behind stickman
    cairo_arc(cr, 156, 72, 110, pi * 0.4, pi * 0.95);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.28);
    cairo_set_line_width(cr, 16);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_stroke(cr);

    // Rope from hook (168, 66) to stickman hand
    double hx = 168.0, hy = 66.0;
    double px = 104.0, py = 158.0;
    cairo_set_source_rgba(cr, 0.14, 0.17, 0.22, 0.92);
    cairo_set_line_width(cr, 6.5);
    cairo_move_to(cr, hx, hy);
    cairo_line_to(cr, px + 14, py - 24);
    cairo_stroke(cr);

    // Coral active hook
    cairo_arc(cr, hx, hy + 3, 21, 0, 2 * pi);
    cairo_set_source_rgba(cr, 0, 0, 0, 0.16);
    cairo_fill(cr);

    cairo_arc(cr, hx, hy, 20, 0, 2 * pi);
    cairo_set_source_rgb(cr, 1.0, 0.28, 0.34);
    cairo_fill(cr);

    cairo_arc(cr, hx, hy, 10, 0, 2 * pi);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_fill(cr);

    // Swinging stickman
    cairo_save(cr);
    cairo_translate(cr, px, py);
    cairo_rotate(cr, 0.56);

    cairo_set_source_rgb(cr, 1.0, 0.28, 0.34);
    cairo_set_line_width(cr, 13);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);

    // Grapple arm
    cairo_move_to(cr, 0, -6);
    cairo_line_to(cr, 0, -40);
    cairo_stroke(cr);

    // Torso
    cairo_move_to(cr, 0, -14);
    cairo_line_to(cr, 0, 16);
    cairo_stroke(cr);

    // Trailing arm
    cairo_move_to(cr, 0, -4);
    cairo_line_to(cr, -24, 12);
    cairo_stroke(cr);

    // Legs
    cairo_move_to(cr, 0, 16);
    cairo_line_to(cr, -14, 34);
    cairo_line_to(cr, -28, 46);
    cairo_stroke(cr);

    cairo_move_to(cr, 0, 16);
    cairo_line_to(cr, 12, 34);
    cairo_line_to(cr, -4, 48);
    cairo_stroke(cr);

    // Head
    cairo_arc(cr, 0, -18, 18, 0, 2 * pi);
    cairo_fill(cr);

    // Eyes
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_arc(cr, 5, -20, 3.6, 0, 2 * pi);
    cairo_fill(cr);
    cairo_arc(cr, 12, -20, 3.6, 0, 2 * pi);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.12, 0.14, 0.18);
    cairo_arc(cr, 6, -20, 1.8, 0, 2 * pi);
    cairo_fill(cr);
    cairo_arc(cr, 13, -20, 1.8, 0, 2 * pi);
    cairo_fill(cr);

    cairo_restore(cr);

    // Inner subtle white border
    cairo_reset_clip(cr);
    roundedRect(cr, 14, 14, S - 28, S - 28, 52);
    cairo_set_source_rgba(cr, 1, 1, 1, 0.45);
    cairo_set_line_width(cr, 4);
    cairo_stroke(cr);

    cairo_surface_flush(surf);
    cairo_status_t st = cairo_surface_write_to_png(surf, outPath);
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
    return (st == CAIRO_STATUS_SUCCESS) ? 0 : 1;
}
