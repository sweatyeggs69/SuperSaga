// SuperSaga's colors for the shared launcher theme (theme.h): burnt orange surfaces a shade
// darker than the SuperSaga logo's orange, with cards and fields stepping darker (so text keeps
// its contrast), gold accent buttons and a pale gold focus ring, after the logo's orange-to-gold
// letters. This is the only theme file that differs between ports.
#include "app/theme.h"

namespace supersaga::theme {

namespace {
ImVec4 rgb(int r, int g, int b, float a = 1.0f) { return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, a); }
}  // namespace

const Palette& palette() {
    static const Palette p{
        rgb(206, 88, 12),           // surface
        rgb(186, 74, 10),           // card
        rgb(166, 63, 9),            // raised
        rgb(148, 54, 8),            // high
        rgb(255, 236, 214, 0.24f),  // line
        rgb(255, 250, 244),         // ink
        rgb(255, 226, 200),         // ink_muted
        rgb(250, 200, 165),         // ink_faint
        rgb(255, 196, 46),          // accent
        rgb(255, 212, 92),          // accent_hover
        rgb(236, 170, 20),          // accent_active
        rgb(255, 196, 46, 0.22f),   // accent_soft
        rgb(64, 24, 4),             // on_accent
        rgb(255, 238, 160),         // highlight
        rgb(186, 255, 176),         // good
        rgb(255, 196, 204),         // bad
        rgb(255, 150, 40),          // glow
    };
    return p;
}

}  // namespace supersaga::theme
