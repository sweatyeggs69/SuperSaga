#pragma once
// Pixel-art upscaling filters for the GBA frame (Settings > Display > Smoothing filter):
// xBRZ (third_party/xbrz, up to 6x) and HQx (third_party/hqx, up to 4x). They round off the
// stair steps of diagonal and curved edges while keeping flat areas and hard edges sharp. The
// presenter runs one on the colored frame, then scales the result to the window smoothly.
// No SDL dependency, so the logic is testable headless.
#include <cstdint>
#include <vector>

#include "options/display.h"

namespace supersaga::display {

// Largest factor the filter can scale by in one pass (1 for Off).
int max_filter_factor(Filter f);

// Factor to run the filter at for a frame drawn dest_h output pixels tall from src_h lines:
// the whole number of output pixels per GBA pixel, kept between 2 and the filter's maximum,
// so the result is scaled down only a little, or not at all. 1 for Off.
int filter_factor(Filter f, int dest_h, int src_h = kHeight);

// Scales w x h 0xAARRGGBB pixels up by `factor` (2 up to max_filter_factor(f)) into `out`,
// which becomes (w * factor) x (h * factor) pixels. Alpha in the result is always 0xFF.
// Returns false, leaving `out` alone, for Off or a factor the filter does not support.
bool upscale(Filter f, int factor, const std::uint32_t* src, int w, int h, std::vector<std::uint32_t>& out);

}  // namespace supersaga::display
