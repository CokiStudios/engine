#pragma once

#include "LoopingDirectXWindow.hpp"

#if defined(__APPLE__) && (!defined(TARGET_OS_IPHONE) || !TARGET_OS_IPHONE) && !defined(LOOPING_NO_SUBPROCESS)
#include <cstddef>
#include <cstdint>

extern "C" {
void lp_asm_clear_bgra32(uint32_t* dst, size_t count, uint32_t bgra);
void lp_asm_fill_rect_bgra32(uint32_t* fb, int fb_w, int fb_h, int x, int y, int w, int h, uint32_t bgra);
uint64_t lp_asm_fnv1a64(const uint8_t* data, size_t len);
float lp_asm_lerp_f32(float a, float b, float t);
}

namespace looping {
namespace mac_native {

int run_mac_native_window(const DirectXWindowSpec& spec, int max_frames = 0, bool show_window = true);
// Script-driven window: runs in the caller's process and blocks until it closes.
int run_mac_live_window(const DirectXWindowSpec& spec, NwLiveHost& host, int max_frames = 0);
// Renders the custom UI off screen, window shape and transparency included. An empty path skips
// the file; `out_rgba` receives premultiplied RGBA rows, top to bottom. Materials are not captured.
bool snapshot_mac_window(const DirectXWindowSpec& spec, const std::string& png_path, double scale = 2.0,
                         std::vector<uint8_t>* out_rgba = nullptr);
int run_mac_nativbuffer_window(const DirectXWindowSpec& spec,
                               const void* bundled_ui_ptr = nullptr,
                               const void* virtual_files_ptr = nullptr,
                               int max_frames = 0,
                               uint64_t* out_digest = nullptr);

} // namespace mac_native
} // namespace looping
#endif
