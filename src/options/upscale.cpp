#include "options/upscale.h"

#include <algorithm>
#include <thread>

#include "hqx.h"
#include "xbrz.h"

namespace supersaga::display {

int max_filter_factor(Filter f) {
    switch (f) {
        case Filter::Xbrz: return xbrz::SCALE_FACTOR_MAX;
        case Filter::Hqx: return 4;
        default: return 1;
    }
}

int filter_factor(Filter f, int dest_h, int src_h) {
    const int max = max_filter_factor(f);
    if (max < 2 || src_h <= 0) return 1;
    return std::clamp(dest_h / src_h, 2, max);
}

namespace {
// xBRZ can scale bands of rows on their own; the frame is small, so a few threads are plenty.
void run_xbrz(int factor, const std::uint32_t* src, std::uint32_t* dst, int w, int h) {
    const unsigned hw = std::thread::hardware_concurrency();
    const int bands = int(std::clamp(hw == 0 ? 1u : hw, 1u, 4u));
    if (bands == 1) {
        xbrz::scale(size_t(factor), src, dst, w, h, xbrz::ColorFormat::rgb);
        return;
    }
    std::vector<std::thread> workers;
    const int rows = (h + bands - 1) / bands;
    for (int b = 1; b < bands; ++b) {
        const int y0 = b * rows, y1 = std::min(h, y0 + rows);
        if (y0 >= y1) break;
        workers.emplace_back([=] { xbrz::scale(size_t(factor), src, dst, w, h, xbrz::ColorFormat::rgb, {}, y0, y1); });
    }
    xbrz::scale(size_t(factor), src, dst, w, h, xbrz::ColorFormat::rgb, {}, 0, std::min(h, rows));
    for (auto& t : workers) t.join();
}
}  // namespace

bool upscale(Filter f, int factor, const std::uint32_t* src, int w, int h, std::vector<std::uint32_t>& out) {
    if (factor < 2 || factor > max_filter_factor(f) || w <= 0 || h <= 0) return false;
    out.resize(std::size_t(w) * std::size_t(factor) * std::size_t(h) * std::size_t(factor));
    if (f == Filter::Xbrz) {
        run_xbrz(factor, src, out.data(), w, h);
    } else {
        switch (factor) {
            case 2: hq2x_32(src, out.data(), w, h); break;
            case 3: hq3x_32(src, out.data(), w, h); break;
            default: hq4x_32(src, out.data(), w, h); break;
        }
    }
    // xBRZ's rgb mode leaves the top byte unset; the texture is ARGB, so make every pixel opaque.
    for (auto& p : out) p |= 0xFF000000u;
    return true;
}

}  // namespace supersaga::display
