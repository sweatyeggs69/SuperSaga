// Headless checks for the display options: layout math, colors, blending, overlays, settings.
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "options/display.h"
#include "options/turbo.h"
#include "options/upscale.h"

using namespace supersaga::display;

static int failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static void layouts() {
    // Native 3:2 window at 4x: fills it exactly.
    Layout l = compute_layout(960, 640, ScaleMode::Integer);
    CHECK(l.pixel_perfect && l.scale_x == 4 && l.scale_y == 4);
    CHECK(l.dest.x == 0 && l.dest.y == 0 && l.dest.w == 960 && l.dest.h == 640);

    // 1080p native: 6x is 1440x960, centered.
    l = compute_layout(1920, 1080, ScaleMode::Integer);
    CHECK(l.scale_x == 6 && l.scale_y == 6 && l.dest.x == 240 && l.dest.y == 60);

    // Widescreen never stretches: a 16:9 view is wider in GBA pixels, scaled uniformly.
    CHECK(wide_width(Aspect::Native) == 240);
    CHECK(wide_width(Aspect::R16x9) == 284);
    CHECK(wide_width(Aspect::R16x10) == 256);
    CHECK(wide_width(Aspect::R16x9) == kMaxWideWidth);
    CHECK(wide_margin(Aspect::R16x9) == 22);
    l = compute_layout(1920, 1080, ScaleMode::Integer, wide_width(Aspect::R16x9), kHeight);
    CHECK(l.scale_x == 6 && l.scale_y == 6 && l.dest.w == 284 * 6 && l.dest.h == 960);
    l = compute_layout(3840, 2160, ScaleMode::Fit, wide_width(Aspect::R16x9), kHeight);
    CHECK(!l.pixel_perfect && l.dest.h == 2160 && l.dest.w <= 3840);

    // Tiny window falls back to fit instead of disappearing.
    l = compute_layout(200, 100, ScaleMode::Integer);
    CHECK(l.dest.w > 0 && l.dest.h > 0 && l.dest.w <= 200 && l.dest.h <= 100);

    // A sweep of window sizes: the frame always fits and keeps square pixels.
    for (int w = 100; w < 4000; w += 97)
        for (int h = 100; h < 2500; h += 89)
            for (int m = 0; m < int(ScaleMode::Count); ++m)
                for (int a = 0; a < int(Aspect::Count); ++a) {
                    const int sw = wide_width(Aspect(a));
                    Layout s = compute_layout(w, h, ScaleMode(m), sw, kHeight);
                    CHECK(s.dest.x >= 0 && s.dest.y >= 0 && s.dest.x + s.dest.w <= w && s.dest.y + s.dest.h <= h);
                    const double px = double(s.dest.w) / sw, py = double(s.dest.h) / kHeight;
                    CHECK(std::abs(px - py) / py < 0.02 || s.dest.w < 50);
                }
}

static void colors() {
    ColorPipeline c;
    CHECK(c.lookup(0x7FFF, ColorMode::Raw) == 0xFFFFFFFFu);
    CHECK(c.lookup(0x0000, ColorMode::Raw) == 0xFF000000u);
    CHECK(c.lookup(0x001F, ColorMode::Raw) == 0xFFFF0000u);  // BGR555 red
    // GBA LCD: white is dimmer and pure red is no longer pure.
    // Vivid: black/white exact, grays stay gray, red gets deeper but stays red.
    CHECK(c.lookup(0x7FFF, ColorMode::Vivid) == 0xFFFFFFFFu);
    CHECK(c.lookup(0x0000, ColorMode::Vivid) == 0xFF000000u);
    {
        const std::uint32_t gray = c.lookup(0x4210, ColorMode::Vivid);  // 16,16,16
        CHECK(((gray >> 16) & 0xFF) == ((gray >> 8) & 0xFF) && ((gray >> 8) & 0xFF) == (gray & 0xFF));
        auto ch = [](std::uint32_t p, int s) { return int((p >> s) & 0xFF); };
        const std::uint32_t raw = c.lookup(0x2A1F, ColorMode::Raw), viv = c.lookup(0x2A1F, ColorMode::Vivid);  // pinkish red
        CHECK(ch(viv, 16) >= ch(raw, 16) - 2);                          // red stays strong
        CHECK(ch(viv, 8) < ch(raw, 8) && ch(viv, 0) < ch(raw, 0));     // the others drop: more saturated
        const std::uint32_t lg = c.lookup(0x03E0 | 6 | (6 << 10), ColorMode::Vivid);  // a green like Luigi's
        CHECK(ch(lg, 8) > ch(lg, 16) && ch(lg, 8) > ch(lg, 0));       // still green
    }
    // Vivid strength: 0% is the game's colors, and a weaker setting saturates less.
    {
        ColorPipeline v;
        auto ch = [](std::uint32_t p, int s) { return int((p >> s) & 0xFF); };
        const int full_green = ch(v.lookup(0x2A1F, ColorMode::Vivid), 8);
        v.set_vivid_strength(50);
        const int half_green = ch(v.lookup(0x2A1F, ColorMode::Vivid), 8);
        CHECK(half_green > full_green && half_green < ch(v.lookup(0x2A1F, ColorMode::Raw), 8));
        v.set_vivid_strength(0);
        for (std::uint16_t px : {std::uint16_t(0x2A1F), std::uint16_t(0x03E6), std::uint16_t(0x1234)})
            CHECK(v.lookup(px, ColorMode::Vivid) == v.lookup(px, ColorMode::Raw));
    }
    const std::uint32_t w = c.lookup(0x7FFF, ColorMode::GbaLcd);
    CHECK((w & 0xFF) < 255 && (w & 0xFF) > 200);
    const std::uint32_t r = c.lookup(0x001F, ColorMode::GbaLcd);
    CHECK(((r >> 8) & 0xFF) > 0 || (r & 0xFF) > 0);
}

static void blending() {
    std::vector<std::uint32_t> a(kPixels, 0xFFFFFFFFu), b(kPixels, 0xFF000000u);
    FrameBlender fb;
    fb.process(a.data(), kPixels, Blend::Mix);
    CHECK(a[0] == 0xFFFFFFFFu);  // first frame passes through
    fb.process(b.data(), kPixels, Blend::Mix);
    CHECK(b[0] == 0xFF808080u || b[0] == 0xFF7F7F7Fu);
    std::vector<std::uint32_t> c(kPixels, 0xFF000000u);
    fb.process(c.data(), kPixels, Blend::Off);
    CHECK(c[0] == 0xFF000000u);
}

static void overlays() {
    std::vector<std::uint32_t> m;
    CHECK(!build_overlay(Overlay::None, 50, 960, 640, m));
    CHECK(!build_overlay(Overlay::Grid, 50, 240, 160, m));  // 1x: no room for lines
    CHECK(build_overlay(Overlay::Grid, 50, 960, 640, m) && m.size() == 960u * 640u);
    CHECK(m[0] == 0xFFFFFFFFu);        // inside a cell
    CHECK(m[3] != 0xFFFFFFFFu);        // last column of the first cell
    CHECK(m[4] == 0xFFFFFFFFu);        // next cell
    CHECK(m[960 * 3] != 0xFFFFFFFFu);  // last row of the first cell
    CHECK(build_overlay(Overlay::Lcd, 50, 1440, 960, m));
    CHECK((m[0] & 0x00FF0000u) == 0x00FF0000u && (m[0] & 0xFF) < 0xFF);  // red stripe first
    CHECK(build_overlay(Overlay::Scanlines, 50, 960, 640, m));
    CHECK(m[0] == 0xFFFFFFFFu && m[960 * 3] != 0xFFFFFFFFu);
    // Wide frame: cells follow the wider source.
    CHECK(build_overlay(Overlay::Grid, 50, 284 * 4, 640, m, 284, 160));
    CHECK(m[3] != 0xFFFFFFFFu && m[4] == 0xFFFFFFFFu);
}

static void settings_roundtrip() {
    std::map<std::string, std::string> kv;
    Settings s;
    s.scale = ScaleMode::Fit;
    s.aspect = Aspect::R16x10;
    s.overlay = Overlay::Lcd;
    s.overlay_strength = 70;
    s.color = ColorMode::GbaLcd;
    s.blend = Blend::Ghost;
    s.ui_size = UiSize::P150;
    s.filter = Filter::Hqx;
    store(s, [&](const std::string& k, const std::string& v) { kv[k] = v; });
    auto get = [&](const std::string& k, const std::string& d) { auto it = kv.find(k); return it == kv.end() ? d : it->second; };
    Settings t = load(get);
    CHECK(t.scale == s.scale && t.aspect == s.aspect && t.overlay == s.overlay);
    CHECK(t.overlay_strength == 70 && t.color == s.color && t.blend == s.blend && t.ui_size == UiSize::P150);
    CHECK(t.filter == Filter::Hqx);
    kv["display.aspect"] = "4:3";  // removed (stretched) setting falls back to native
    kv["display.overlay_strength"] = "x";
    t = load(get);
    CHECK(t.aspect == Aspect::Native && t.overlay_strength == 40);
    kv["display.aspect"] = "21:9";  // removed wider shapes fall back to 16:9
    CHECK(load(get).aspect == Aspect::R16x9);
    kv["display.aspect"] = "32:9";
    CHECK(load(get).aspect == Aspect::R16x9);
}

static void turbo() {
    using namespace supersaga::input;
    CHECK(turbo_period(5) == 12 && turbo_period(1) == 60);
    CHECK(turbo_period(99) == 12 && turbo_period(0) == 60);  // never faster than 5 per second
    TurboSettings t;
    t.enabled = true;
    t.rate = 5;
    t.buttons = 0x1;  // A only
    TurboState st;
    // Holding A and B for one second: A pulses 5 times, B stays held.
    int presses = 0, b_frames = 0;
    bool prev = false;
    for (int f = 0; f < 60; ++f) {
        const std::uint16_t m = st.step(0x3, t);
        const bool a = m & 0x1;
        if (a && !prev) ++presses;
        prev = a;
        if (m & 0x2) ++b_frames;
        if (f < 6) CHECK(a);       // first press lands on the first frame
        else if (f < 12) CHECK(!a);
    }
    CHECK(presses == 5 && b_frames == 60);
    // Releasing restarts the cycle so the next tap is a press right away.
    CHECK(st.step(0x0, t) == 0);
    CHECK(st.step(0x1, t) == 0x1);
    // Off: buttons pass through untouched.
    t.enabled = false;
    st.reset();
    for (int f = 0; f < 30; ++f) CHECK(st.step(0x3, t) == 0x3);
}

static void ui_scaling() {
    // macOS (content scale 1): the default window and anything up to 1280x800 points is 100%.
    CHECK(ui_scale(UiSize::Auto, 960, 640, 1.0f) == 1.0f);
    CHECK(ui_scale(UiSize::Auto, 1280, 800, 1.0f) == 1.0f);
    // Fullscreen on a 1440x900 MacBook: a little bigger; on a 1080p screen about a third bigger.
    CHECK(ui_scale(UiSize::Auto, 1440, 900, 1.0f) == 1.125f);
    CHECK(ui_scale(UiSize::Auto, 1920, 1080, 1.0f) == 1.25f);
    // 1440p and 4K at 100%: the menus keep the same share of the screen.
    CHECK(ui_scale(UiSize::Auto, 2560, 1440, 1.0f) == 1.75f);
    CHECK(ui_scale(UiSize::Auto, 3840, 2160, 1.0f) == 2.625f);
    // Windows at 150%: the system scaling applies even in a small window...
    CHECK(ui_scale(UiSize::Auto, 1440, 960, 1.5f) == 1.5f);
    // ...and 4K at 150% looks like 1440p at 100%.
    CHECK(ui_scale(UiSize::Auto, 3840, 2160, 1.5f) == 2.625f);
    // Too small a window for 150%: shrinks to fit the menus, never below 100%.
    CHECK(ui_scale(UiSize::Auto, 960, 640, 1.5f) == 1.25f);
    CHECK(ui_scale(UiSize::Auto, 720, 480, 1.5f) == 1.0f);
    CHECK(ui_scale(UiSize::P200, 600, 400, 1.0f) == 1.0f);
    // Fixed sizes ignore the window size but include the system scaling.
    CHECK(ui_scale(UiSize::P100, 3840, 2160, 1.0f) == 1.0f);
    CHECK(ui_scale(UiSize::P150, 3840, 2160, 1.0f) == 1.5f);
    CHECK(ui_scale(UiSize::P150, 3840, 2160, 2.0f) == 3.0f);
    CHECK(ui_scale(UiSize::P200, 7680, 4320, 3.0f) == kUiMaxScale);
    // Bad input from the platform falls back to 100%.
    CHECK(ui_scale(UiSize::Auto, 0, 0, 0.0f) == 1.0f);

    // Starting window: whole multiples of 240x160 in three quarters of the usable area.
    Size2 w = default_window_size(1440, 875);  // 13" MacBook Air
    CHECK(w.w == 960 && w.h == 640);
    w = default_window_size(2560, 1400);  // 1440p
    CHECK(w.w == 1440 && w.h == 960);
    w = default_window_size(1366, 728);  // small laptop: never below 3x
    CHECK(w.w == 720 && w.h == 480);

    // Fit at a fractional scale draws through a prescaled copy; exact fits do not.
    Layout l = compute_layout(1920, 1080, ScaleMode::Fit);
    CHECK(!l.pixel_perfect && l.prescale == 7 && l.dest.h == 1080);
    l = compute_layout(1920, 960, ScaleMode::Fit);
    CHECK(l.prescale == 0 && l.dest.h == 960);
    l = compute_layout(1920, 1080, ScaleMode::Integer);
    CHECK(l.prescale == 0);
}

static void filters() {
    // Factor follows the window's whole-number scale, between 2 and the filter's maximum.
    CHECK(filter_factor(Filter::Off, 960) == 1);
    CHECK(filter_factor(Filter::Bilinear, 960) == 1);  // GPU-only, no upscale pass
    CHECK(std::string(name(Filter::Bilinear)) == "Bilinear");
    CHECK(filter_factor(Filter::Xbrz, 160) == 2 && filter_factor(Filter::Hqx, 160) == 2);
    CHECK(filter_factor(Filter::Xbrz, 640) == 4 && filter_factor(Filter::Xbrz, 700) == 4);
    CHECK(filter_factor(Filter::Xbrz, 2160) == 6 && filter_factor(Filter::Hqx, 2160) == 4);

    // Off and unsupported factors do nothing.
    std::vector<std::uint32_t> src(kMaxWideWidth * kHeight, 0xFF336699u), out;
    CHECK(!upscale(Filter::Off, 2, src.data(), kMaxWideWidth, kHeight, out) && out.empty());
    CHECK(!upscale(Filter::Hqx, 5, src.data(), kMaxWideWidth, kHeight, out) && out.empty());

    // Every factor gives the right size, and a flat color stays exactly that color.
    for (Filter f : {Filter::Xbrz, Filter::Hqx})
        for (int k = 2; k <= max_filter_factor(f); ++k) {
            CHECK(upscale(f, k, src.data(), kMaxWideWidth, kHeight, out));
            CHECK(out.size() == std::size_t(kMaxWideWidth * k * kHeight * k));
            bool flat = true;
            for (auto p : out) flat &= p == 0xFF336699u;
            CHECK(flat);
        }

    // A diagonal edge gets in-between colors (it was smoothed), and the result is opaque.
    for (int y = 0; y < kHeight; ++y)
        for (int x = 0; x < kWidth; ++x) src[std::size_t(y * kWidth + x)] = x > y ? 0xFFFFFFFFu : 0xFF000000u;
    for (Filter f : {Filter::Xbrz, Filter::Hqx}) {
        CHECK(upscale(f, 4, src.data(), kWidth, kHeight, out));
        bool mixed = false, opaque = true;
        for (auto p : out) {
            mixed |= p != 0xFFFFFFFFu && p != 0xFF000000u;
            opaque &= (p >> 24) == 0xFF;
        }
        CHECK(mixed && opaque);
    }
}

int main() {
    filters();
    turbo();
    ui_scaling();
    layouts();
    colors();
    blending();
    overlays();
    settings_roundtrip();
    if (failures) std::fprintf(stderr, "%d check(s) failed\n", failures);
    else std::printf("display tests passed\n");
    return failures ? 1 : 0;
}
