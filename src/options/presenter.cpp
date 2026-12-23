#include "options/presenter.h"

#include <algorithm>
#include <sstream>

#include "options/upscale.h"

namespace supersaga {

using namespace display;

Presenter::Presenter(SDL_Renderer* renderer, SettingsIO io) : renderer_(renderer), io_(std::move(io)) {
    reload();
    // We place the frame ourselves, in physical pixels.
    SDL_SetRenderLogicalPresentation(renderer_, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
}

Presenter::~Presenter() {
    if (overlay_) SDL_DestroyTexture(overlay_);
    if (filtered_) SDL_DestroyTexture(filtered_);
    if (prescaled_) SDL_DestroyTexture(prescaled_);
    if (screen_) SDL_DestroyTexture(screen_);
}

void Presenter::reload() {
    if (io_.get) settings_ = load(io_.get);
}

void Presenter::show_message(const std::string& text, double seconds) {
    message_.clear();
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);) message_.push_back(line);
    message_until_ns_ = SDL_GetTicksNS() + std::uint64_t(seconds * 1e9);
}

void Presenter::present(const std::uint16_t* frame, int width, const std::string& prompt) {
    draw(frame, width, prompt);
    SDL_RenderPresent(renderer_);
}

void Presenter::draw(const std::uint16_t* frame, int width, const std::string& prompt) {
    width = std::clamp(width, 1, kMaxWideWidth);
    if (!screen_ || width != screen_w_) {
        if (screen_) SDL_DestroyTexture(screen_);
        screen_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, kHeight);
        SDL_SetTextureScaleMode(screen_, SDL_SCALEMODE_NEAREST);
        screen_linear_ = false;
        screen_w_ = width;
    }
    const int count = width * kHeight;
    rgb_.resize(std::size_t(count));
    if (settings_.color == display::ColorMode::Vivid) colors_.set_vivid_strength(settings_.vivid_strength);
    colors_.convert(frame, rgb_.data(), count, settings_.color);
    blender_.process(rgb_.data(), count, settings_.blend);
    SDL_UpdateTexture(screen_, nullptr, rgb_.data(), width * int(sizeof(std::uint32_t)));
    filter_stale_ = true;
    redraw(prompt);
}

void Presenter::redraw(const std::string& prompt) {
    if (!screen_) return;
    // The layout below is in physical pixels. The UI frame before this one may have left the
    // render scale at the display density (ImGui draws at 2x on Retina), which would draw the
    // game doubled and partly off screen, so always reset it here.
    SDL_SetRenderScale(renderer_, 1.0f, 1.0f);
    int out_w = 0, out_h = 0;
    SDL_GetCurrentRenderOutputSize(renderer_, &out_w, &out_h);
    const Layout layout = compute_layout(out_w, out_h, settings_.scale, screen_w_, kHeight);
    const SDL_FRect dst{float(layout.dest.x), float(layout.dest.y), float(layout.dest.w), float(layout.dest.h)};

    // Fit at a fractional scale: scale up by a whole number with hard edges first, then
    // smooth down the last bit, so the pixels all look the same size instead of some being a
    // screen pixel wider than others. Falls back to plain nearest if render targets fail.
    SDL_Texture* src = screen_;
    // Smoothing filter: scale the frame up with xBRZ or HQx by about the window's own factor,
    // then let the GPU smooth the rest of the way (sharp-bilinear prescaling is not needed).
    const Filter filter = settings_.filter;
    // Bilinear: the GPU blends the raw frame straight to the window, no prescale needed.
    const bool bilinear = filter == Filter::Bilinear;
    if (bilinear != screen_linear_) {
        SDL_SetTextureScaleMode(screen_, bilinear ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
        screen_linear_ = bilinear;
    }
    const int factor = filter_factor(filter, layout.dest.h, kHeight);
    if (factor > 1 && rgb_.size() == std::size_t(screen_w_) * kHeight) {
        if (filter_stale_ || factor != filtered_factor_ || filter != filtered_filter_) {
            if (upscale(filter, factor, rgb_.data(), screen_w_, kHeight, upscaled_)) {
                const int fw = screen_w_ * factor, fh = kHeight * factor;
                if (!filtered_ || fw != filtered_w_ || fh != filtered_h_) {
                    if (filtered_) SDL_DestroyTexture(filtered_);
                    filtered_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, fw, fh);
                    if (filtered_) SDL_SetTextureScaleMode(filtered_, SDL_SCALEMODE_LINEAR);
                    filtered_w_ = fw;
                    filtered_h_ = fh;
                }
                if (filtered_) SDL_UpdateTexture(filtered_, nullptr, upscaled_.data(), fw * int(sizeof(std::uint32_t)));
                filtered_factor_ = factor;
                filtered_filter_ = filter;
                filter_stale_ = false;
            }
        }
        if (filtered_ && !filter_stale_) src = filtered_;
    }
    if (src == screen_ && !bilinear && layout.prescale > 1) {
        const int pw = screen_w_ * layout.prescale, ph = kHeight * layout.prescale;
        if (!prescaled_ || pw != prescaled_w_ || ph != prescaled_h_) {
            if (prescaled_) SDL_DestroyTexture(prescaled_);
            prescaled_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, pw, ph);
            if (prescaled_) SDL_SetTextureScaleMode(prescaled_, SDL_SCALEMODE_LINEAR);
            prescaled_w_ = pw;
            prescaled_h_ = ph;
        }
        if (prescaled_ && SDL_SetRenderTarget(renderer_, prescaled_)) {
            SDL_RenderTexture(renderer_, screen_, nullptr, nullptr);
            SDL_SetRenderTarget(renderer_, nullptr);
            src = prescaled_;
        }
    }
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    SDL_RenderTexture(renderer_, src, nullptr, &dst);

    // The overlay is a multiply mask at the exact output size, rebuilt only when it changes.
    // Overlays line up with the original pixel cells, so none is drawn over a smoothing filter.
    const Overlay overlay = (src == filtered_ || bilinear) ? Overlay::None : settings_.overlay;
    if (layout.dest.w != overlay_w_ || layout.dest.h != overlay_h_ || overlay != overlay_kind_ ||
        settings_.overlay_strength != overlay_strength_ || screen_w_ != overlay_cells_) {
        overlay_cells_ = screen_w_;
        overlay_w_ = layout.dest.w;
        overlay_h_ = layout.dest.h;
        overlay_kind_ = overlay;
        overlay_strength_ = settings_.overlay_strength;
        if (overlay_) SDL_DestroyTexture(overlay_);
        overlay_ = nullptr;
        if (build_overlay(overlay_kind_, overlay_strength_, overlay_w_, overlay_h_, overlay_pixels_, screen_w_, kHeight)) {
            overlay_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC,
                                         overlay_w_, overlay_h_);
            if (overlay_) {
                SDL_UpdateTexture(overlay_, nullptr, overlay_pixels_.data(), overlay_w_ * 4);
                SDL_SetTextureBlendMode(overlay_, SDL_BLENDMODE_MOD);
                SDL_SetTextureScaleMode(overlay_, SDL_SCALEMODE_NEAREST);
            }
        }
        overlay_pixels_.clear();
        overlay_pixels_.shrink_to_fit();
    }
    if (overlay_) SDL_RenderTexture(renderer_, overlay_, nullptr, &dst);

    if (!prompt.empty()) draw_text_lines({prompt}, true);
    if (!message_.empty()) {
        if (SDL_GetTicksNS() < message_until_ns_) draw_text_lines(message_, false);
        else message_.clear();
    }
    if (!capture_path_.empty()) {
        if (SDL_Surface* shot = SDL_RenderReadPixels(renderer_, nullptr)) {
            if (!SDL_SaveBMP(shot, capture_path_.c_str()))
                SDL_Log("supersaga: could not save %s: %s", capture_path_.c_str(), SDL_GetError());
            SDL_DestroySurface(shot);
        }
        capture_path_.clear();
    }
}

// Small on-screen text using SDL's built-in 8x8 debug font, scaled for high-DPI screens.
void Presenter::draw_text_lines(const std::vector<std::string>& lines, bool top) {
    int out_w = 0, out_h = 0;
    SDL_GetCurrentRenderOutputSize(renderer_, &out_w, &out_h);
    const float scale = float(std::max(1, std::min(out_w / 480, out_h / 320)));
    const float w = float(out_w) / scale, h = float(out_h) / scale;
    const float line_h = 11.0f, pad = 6.0f;
    size_t longest = 0;
    for (const auto& l : lines) longest = std::max(longest, l.size());
    const float box_w = std::min(w - 2 * pad, float(longest) * 8.0f + 2 * pad);
    const float box_h = float(lines.size()) * line_h + 2 * pad - 3.0f;
    const float x = pad, y = top ? pad : h - box_h - pad;

    SDL_SetRenderScale(renderer_, scale, scale);
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    // Theme colors (theme.h), repeated here because the presenter has no ImGui dependency.
    SDL_SetRenderDrawColor(renderer_, 0x0A, 0x14, 0x30, 220);  // navy
    const SDL_FRect box{x, y, box_w, box_h};
    SDL_RenderFillRect(renderer_, &box);
    SDL_SetRenderDrawColor(renderer_, 0xE2, 0xD6, 0x96, 255);  // pale gold
    for (size_t i = 0; i < lines.size(); ++i)
        SDL_RenderDebugText(renderer_, x + pad, y + pad + float(i) * line_h, lines[i].c_str());
    SDL_SetRenderScale(renderer_, 1.0f, 1.0f);
}

}  // namespace supersaga
