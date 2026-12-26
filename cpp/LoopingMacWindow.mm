#include "LoopingMacWindow.hpp"
#include "NativBuffer.hpp"

#if defined(__APPLE__) && (!defined(TARGET_OS_IPHONE) || !TARGET_OS_IPHONE) && !defined(LOOPING_NO_SUBPROCESS)

#import <Cocoa/Cocoa.h>
#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace looping {
namespace mac_native {

namespace {

inline uint32_t parse_hex_bgra(const std::string& hex, uint8_t alpha = 255) {
    std::string s = hex;
    if (!s.empty() && s[0] == '#') s.erase(0, 1);
    if (s.size() == 3) {
        std::string exp;
        for (char c : s) { exp.push_back(c); exp.push_back(c); }
        s = exp;
    }
    if (s.size() < 6) return (static_cast<uint32_t>(alpha) << 24) | 0x0038BDF8u;
    unsigned int r = 56, g = 189, b = 248;
    std::sscanf(s.substr(0, 2).c_str(), "%x", &r);
    std::sscanf(s.substr(2, 2).c_str(), "%x", &g);
    std::sscanf(s.substr(4, 2).c_str(), "%x", &b);
    return (static_cast<uint32_t>(alpha) << 24) |
           ((r & 0xFFu) << 16) |
           ((g & 0xFFu) << 8) |
           (b & 0xFFu);
}

inline NSColor* nscolor_from_hex(const std::string& hex, CGFloat alpha = 1.0) {
    std::string s = hex;
    if (!s.empty() && s[0] == '#') s.erase(0, 1);
    CGFloat finalAlpha = alpha;
    if (s.size() == 8) {
        unsigned int a8 = 255;
        std::sscanf(s.substr(6, 2).c_str(), "%x", &a8);
        finalAlpha = (a8 / 255.0) * alpha;
        s = s.substr(0, 6);
    }
    uint32_t bgra = parse_hex_bgra(s, 255);
    CGFloat r = ((bgra >> 16) & 0xFF) / 255.0;
    CGFloat g = ((bgra >> 8) & 0xFF) / 255.0;
    CGFloat b = (bgra & 0xFF) / 255.0;
    return [NSColor colorWithCalibratedRed:r green:g blue:b alpha:finalAlpha];
}

inline std::string unescape_display_text(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\\' && i + 1 < raw.size()) {
            char next = raw[i + 1];
            if (next == 'n') { out.push_back('\n'); ++i; continue; }
            if (next == 't') { out += "  "; ++i; continue; }
        }
        out.push_back(raw[i]);
    }
    return out;
}

inline bool hex_is_light(const std::string& hex) {
    uint32_t bgra = parse_hex_bgra(hex, 255);
    double r = ((bgra >> 16) & 0xFF) / 255.0;
    double g = ((bgra >> 8) & 0xFF) / 255.0;
    double b = (bgra & 0xFF) / 255.0;
    return (0.299 * r + 0.587 * g + 0.114 * b) > 0.58;
}

inline uint32_t shade_bgra(uint32_t bgra, double lit) {
    lit = std::max(0.15, std::min(1.0, lit));
    uint32_t a = (bgra >> 24) & 0xFFu;
    uint32_t r = static_cast<uint32_t>(((bgra >> 16) & 0xFFu) * lit);
    uint32_t g = static_cast<uint32_t>(((bgra >> 8) & 0xFFu) * lit);
    uint32_t b = static_cast<uint32_t>((bgra & 0xFFu) * lit);
    return (a << 24) | (std::min(255u, r) << 16) | (std::min(255u, g) << 8) | std::min(255u, b);
}

inline void draw_line_bgra(uint32_t* fb, int w, int h, int x0, int y0, int x1, int y1, uint32_t bgra) {
    int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (int steps = 0; steps < 4096; ++steps) {
        if (x0 >= 0 && x0 < w && y0 >= 0 && y0 < h) {
            fb[y0 * w + x0] = bgra;
        }
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

inline void fill_triangle_bgra(uint32_t* fb, int w, int h,
                               double x0, double y0, double x1, double y1, double x2, double y2,
                               uint32_t bgra) {
    int min_x = std::max(0, static_cast<int>(std::floor(std::min({x0, x1, x2}))));
    int max_x = std::min(w - 1, static_cast<int>(std::ceil(std::max({x0, x1, x2}))));
    int min_y = std::max(0, static_cast<int>(std::floor(std::min({y0, y1, y2}))));
    int max_y = std::min(h - 1, static_cast<int>(std::ceil(std::max({y0, y1, y2}))));
    if (min_x > max_x || min_y > max_y) return;

    double area = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);
    if (std::abs(area) < 1e-6) return;
    double inv_area = 1.0 / area;

    for (int py = min_y; py <= max_y; ++py) {
        double cy = py + 0.5;
        for (int px = min_x; px <= max_x; ++px) {
            double cx = px + 0.5;
            double w0 = ((x1 - cx) * (y2 - cy) - (y1 - cy) * (x2 - cx)) * inv_area;
            double w1 = ((x2 - cx) * (y0 - cy) - (y2 - cy) * (x0 - cx)) * inv_area;
            double w2 = 1.0 - w0 - w1;
            if (w0 >= -1e-4 && w1 >= -1e-4 && w2 >= -1e-4) {
                fb[py * w + px] = bgra;
            }
        }
    }
}

struct StageBullet {
    double x = 0, y = 0, vx = 0, vy = 0, ttl = 1.6;
    double radius = 5.0;
    double damage = 25.0;
    bool from_player = true;
    uint32_t color = 0xFF00F5D4u;
};

struct StageSimParticle {
    double x = 0, y = 0, vx = 0, vy = 0, life = 0.4, max_life = 0.4;
    uint32_t color = 0xFF38BDF8u;
};

struct StageSimState {
    DirectXWindowSpec spec;
    DirectXWindowSpec initial_spec;
    std::vector<uint32_t> fb;
    int fb_w = 560;
    int fb_h = 340;

    bool key_left = false;
    bool key_right = false;
    bool key_up = false;
    bool key_down = false;
    bool key_jump = false;
    bool key_shoot = false;
    bool key_dash = false;
    bool prev_jump = false;
    bool prev_dash = false;

    double cam_x = 0.0;
    double cam_yaw = 0.25;
    double cam_pitch = 0.28;
    double time_sec = 0.0;
    int score = 0;
    int lives = 3;
    int max_lives = 3;
    int active_preset_idx = 0;
    bool game_over = false;
    bool game_won = false;
    int frame_count = 0;
    uint64_t last_frame_hash = 0;

    std::vector<StageBullet> bullets;
    std::vector<StageSimParticle> particles;
    std::unordered_map<std::string, double> slider_values;
    std::unordered_map<std::string, bool> toggle_values;
    std::unordered_map<std::string, std::string> input_values;
    std::unordered_map<std::string, std::string> script_vars;
    std::vector<std::string> logs;

    void init(const DirectXWindowSpec& s, int w_px, int h_px) {
        initial_spec = s;
        spec = s;
        fb_w = std::max(160, w_px);
        fb_h = std::max(120, h_px);
        fb.assign(static_cast<size_t>(fb_w) * static_cast<size_t>(fb_h), 0xFF070B14u);
        reset_stage();
        logs.push_back("[ASM+Cocoa] Zero-Python Mac Native Window initialized (" +
                       std::to_string(fb_w) + "x" + std::to_string(fb_h) + ")");
    }

    void reset_stage() {
        spec = initial_spec;
        bullets.clear();
        particles.clear();
        cam_x = 0.0;
        score = 0;
        lives = std::max(1, spec.lives);
        max_lives = lives;
        active_preset_idx = 0;
        game_over = false;
        game_won = false;
        script_vars.clear();
        for (const auto& kv : spec.init_vars) {
            script_vars[kv.first] = kv.second;
        }
        slider_values.clear();
        for (const auto& sl : spec.sliders) {
            if (!sl.binding.empty()) slider_values[sl.binding] = sl.current_val;
        }
        toggle_values.clear();
        for (const auto& tg : spec.toggles) {
            if (!tg.binding.empty()) toggle_values[tg.binding] = tg.is_checked;
        }
        input_values.clear();
        for (const auto& inp : spec.inputs) {
            if (!inp.binding.empty()) input_values[inp.binding] = inp.value;
        }
    }

    std::string resolve_template(const std::string& raw) const {
        if (raw.find('{') == std::string::npos) return raw;
        std::string out;
        out.reserve(raw.size() + 16);
        size_t i = 0;
        while (i < raw.size()) {
            if (raw[i] == '{') {
                size_t close = raw.find('}', i);
                if (close != std::string::npos) {
                    std::string key = raw.substr(i + 1, close - i - 1);
                    auto sit = slider_values.find(key);
                    if (sit != slider_values.end()) {
                        char buf[48];
                        std::snprintf(buf, sizeof(buf), "%.2f", sit->second);
                        std::string num_s = buf;
                        while (num_s.find('.') != std::string::npos && (num_s.back() == '0' || num_s.back() == '.')) {
                            char ch = num_s.back();
                            num_s.pop_back();
                            if (ch == '.') break;
                        }
                        out += num_s;
                        i = close + 1;
                        continue;
                    }
                    auto tit = toggle_values.find(key);
                    if (tit != toggle_values.end()) {
                        out += (tit->second ? "true" : "false");
                        i = close + 1;
                        continue;
                    }
                    auto vit = script_vars.find(key);
                    if (vit != script_vars.end()) {
                        out += vit->second;
                        i = close + 1;
                        continue;
                    }
                }
            }
            out += raw[i++];
        }
        return out;
    }

    bool activate_preset(int idx) {
        if (idx < 0 || idx >= static_cast<int>(spec.stage_presets.size())) return false;
        active_preset_idx = idx;
        const auto& pr = spec.stage_presets[static_cast<size_t>(idx)];
        for (auto& e : spec.entities_2d) {
            if (e.is_player || e.type == "player") {
                e.x = pr.x;
                e.y = pr.y;
                e.vx = 0.0;
                e.vy = -120.0;
                e.spawn_x = pr.x;
                e.spawn_y = pr.y;
                e.overdrive = pr.overdrive;
                break;
            }
        }
        if (pr.gravity > 0) spec.gravity = pr.gravity;
        if (pr.friction > 0) spec.friction = pr.friction;
        if (!pr.bg.empty()) spec.bg_color = pr.bg;
        if (!pr.color.empty()) spec.scenario_accent = pr.color;
        spec.scenario_name = pr.label;
        logs.push_back("[Stage Preset] " + pr.label);
        return true;
    }

    void spawn_burst(double x, double y, uint32_t col, int count = 12) {
        for (int i = 0; i < count; ++i) {
            if (particles.size() >= 180) particles.erase(particles.begin());
            double ang = (static_cast<double>(i) / std::max(1, count)) * 6.2831853 + time_sec;
            double spd = 60.0 + ((i * 37) % 120);
            particles.push_back({x, y, std::cos(ang) * spd, std::sin(ang) * spd - 30.0, 0.35, 0.35, col});
        }
    }

    void step(double dt) {
        dt = std::max(0.001, std::min(0.05, dt));
        time_sec += dt;
        frame_count++;

        // 1. ASM fast clear
        uint32_t bg = parse_hex_bgra(spec.bg_color, 255);
        lp_asm_clear_bgra32(fb.data(), fb.size(), bg);

        bool has_3d = spec.is_3d_mode || !spec.entities_3d.empty();
        if (has_3d) {
            step_and_render_3d(dt);
        } else {
            step_and_render_2d(dt);
        }

        last_frame_hash = lp_asm_fnv1a64(reinterpret_cast<const uint8_t*>(fb.data()),
                                          fb.size() * sizeof(uint32_t));
    }

    void step_and_render_2d(double dt) {
        double world_w = std::max(400.0, spec.world_width);
        double world_h = std::max(240.0, spec.world_height);
        double sy = static_cast<double>(fb_h) / world_h;
        double view_w = std::max(200.0, static_cast<double>(fb_w) / std::max(0.1, sy));
        double sx = (world_w <= view_w) ? (static_cast<double>(fb_w) / world_w) : sy;

        // Subtle scrolling cyber grid
        uint32_t grid_c = shade_bgra(parse_hex_bgra(spec.card_border, 255), 0.7);
        int gx_off = static_cast<int>(std::fmod(cam_x * sx, 40.0));
        for (int gx = -gx_off; gx < fb_w; gx += 40) {
            if (gx >= 0) lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, gx, 0, 1, fb_h, grid_c);
        }
        for (int gy = 0; gy < fb_h; gy += 40) {
            lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, 0, gy, fb_w, 1, grid_c);
        }

        DxEntity2DSpec* player = nullptr;
        for (auto& e : spec.entities_2d) {
            if (e.is_player || e.type == "player") {
                player = &e;
                break;
            }
        }

        // 1. Update dynamic platforms, lasers, saws, turrets, enemies, boss
        for (auto& e : spec.entities_2d) {
            if (!e.alive) continue;
            if (e.pulse > 0.0) e.pulse = std::max(0.0, e.pulse - dt * 3.0);
            if (e.type == "moving_platform") {
                double spd = e.speed > 0 ? e.speed : 80.0;
                if (e.axis == "y") {
                    e.y += e.dir * spd * dt;
                    e.vx = 0; e.vy = e.dir * spd;
                    if (e.max_pos > e.min_pos) {
                        if (e.y >= e.max_pos) { e.y = e.max_pos; e.dir = -1.0; }
                        if (e.y <= e.min_pos) { e.y = e.min_pos; e.dir = 1.0; }
                    }
                } else {
                    e.x += e.dir * spd * dt;
                    e.vx = e.dir * spd; e.vy = 0;
                    if (e.max_pos > e.min_pos) {
                        if (e.x >= e.max_pos) { e.x = e.max_pos; e.dir = -1.0; }
                        if (e.x <= e.min_pos) { e.x = e.min_pos; e.dir = 1.0; }
                    }
                }
            } else if (e.type == "laser_hazard") {
                e.timer += dt;
                if (e.timer >= std::max(0.2, e.interval)) {
                    e.timer = 0.0;
                    e.active = !e.active;
                }
            } else if (e.type == "saw") {
                double spd = e.speed > 0 ? e.speed : 120.0;
                if (e.max_pos > e.min_pos) {
                    if (e.axis == "y") {
                        e.y += e.dir * spd * dt;
                        if (e.y >= e.max_pos) { e.y = e.max_pos; e.dir = -1.0; }
                        if (e.y <= e.min_pos) { e.y = e.min_pos; e.dir = 1.0; }
                    } else {
                        e.x += e.dir * spd * dt;
                        if (e.x >= e.max_pos) { e.x = e.max_pos; e.dir = -1.0; }
                        if (e.x <= e.min_pos) { e.x = e.min_pos; e.dir = 1.0; }
                    }
                }
            } else if (e.type == "turret" && player && !game_over) {
                e.fire_timer += dt;
                double dist = std::hypot(player->x - e.x, player->y - e.y);
                double rng = e.max_pos > 0 ? e.max_pos : 480.0;
                if (dist < rng && e.fire_timer >= std::max(0.4, e.fire_rate)) {
                    e.fire_timer = 0.0;
                    double dx = (player->x + player->w * 0.5) - (e.x + e.w * 0.5);
                    double dy = (player->y + player->h * 0.5) - (e.y + e.h * 0.5);
                    double len = std::max(1.0, std::hypot(dx, dy));
                    bullets.push_back({e.x + e.w * 0.5, e.y + e.h * 0.5, (dx / len) * 300.0, (dy / len) * 300.0,
                                       2.5, 5.5, 22.0, false, 0xFFF43F5Eu});
                }
            } else if (e.type == "enemy" || e.type == "boss") {
                double lo = e.min_pos;
                double hi = e.max_pos;
                if (hi > lo) {
                    e.x += e.dir * (e.speed > 0 ? e.speed : 80.0) * dt;
                    if (e.x < lo) { e.x = lo; e.dir = 1.0; }
                    if (e.x > hi) { e.x = hi; e.dir = -1.0; }
                }
                if (e.type == "boss" && player && !game_over) {
                    e.fire_timer += dt;
                    if (e.fire_timer >= std::max(0.5, e.fire_rate)) {
                        e.fire_timer = 0.0;
                        double pdir = (player->x < e.x) ? -1.0 : 1.0;
                        bullets.push_back({e.x + e.w * 0.5, e.y + e.h * 0.4, pdir * 310.0, -25.0,
                                           2.5, 6.5, 25.0, false, 0xFFEF4444u});
                    }
                }
            }
        }

        // 2. Player physics, zones & collisions
        if (player && !game_over) {
            if (player->coyote_timer > 0) player->coyote_timer -= dt;
            if (player->jump_buf_timer > 0) player->jump_buf_timer -= dt;
            if (player->invuln_timer > 0) player->invuln_timer -= dt;
            if (player->dash_cd > 0) player->dash_cd -= dt;
            if (player->teleport_cd > 0) player->teleport_cd -= dt;
            if (player->shield_timer > 0) player->shield_timer -= dt;
            if (player->shoot_cd > 0) player->shoot_cd -= dt;

            bool wants_dash = key_dash && !prev_dash;
            double spd = player->speed > 0 ? player->speed : 240.0;
            if (wants_dash && player->dash_cd <= 0 && player->dash_timer <= 0) {
                player->dash_timer = 0.16;
                player->dash_cd = 0.65;
                player->vx = player->facing * spd * 2.4;
                player->vy = 0.0;
                spawn_burst(player->x + player->w * 0.5, player->y + player->h * 0.5, 0xFF00F5D4u, 10);
            }

            if (key_shoot && player->shoot_cd <= 0) {
                double px = player->x + (player->facing > 0 ? player->w : 0.0);
                double py = player->y + player->h * 0.45;
                bullets.push_back({px, py, player->facing * 600.0, 0.0, 1.6,
                                   player->overdrive ? 7.0 : 5.0, player->overdrive ? 40.0 : 25.0, true,
                                   parse_hex_bgra(player->overdrive ? "#f59e0b" : spec.accent_color, 255)});
                player->shoot_cd = player->overdrive ? 0.14 : 0.22;
            }

            if (player->dash_timer > 0) {
                player->dash_timer -= dt;
            } else {
                double move = 0.0;
                if (key_left) { move -= 1.0; player->facing = -1; }
                if (key_right) { move += 1.0; player->facing = 1; }
                if (move != 0.0) {
                    player->vx = lp_asm_lerp_f32(static_cast<float>(player->vx), static_cast<float>(move * spd), 0.4f);
                } else {
                    player->vx *= std::clamp(spec.friction, 0.5, 0.98);
                }

                bool jump_now = (key_jump || key_up);
                if (jump_now && !prev_jump) player->jump_buf_timer = 0.12;
                prev_jump = jump_now;

                if (player->jump_buf_timer > 0) {
                    double jf = player->jump_force > 0 ? player->jump_force : 440.0;
                    if (player->coyote_timer > 0 && !player->is_jumping) {
                        player->vy = -jf;
                        player->is_jumping = true;
                        player->coyote_timer = 0.0;
                        player->jump_buf_timer = 0.0;
                        player->can_double_jump = true;
                        spawn_burst(player->x + player->w * 0.5, player->y + player->h, 0xFF38BDF8u, 8);
                    } else if (player->can_double_jump && player->is_jumping) {
                        player->vy = -jf * 0.92;
                        player->can_double_jump = false;
                        player->jump_buf_timer = 0.0;
                        spawn_burst(player->x + player->w * 0.5, player->y + player->h, 0xFFC084FCu, 10);
                    }
                }

                double g_scale = 1.0, wx = 0.0, wy = 0.0;
                for (const auto& gz : spec.entities_2d) {
                    if (gz.type == "gravity_zone" &&
                        player->x + player->w > gz.x && player->x < gz.x + gz.w &&
                        player->y + player->h > gz.y && player->y < gz.y + gz.h) {
                        g_scale = gz.scale;
                        wx = gz.wind_x;
                        wy = gz.wind_y;
                    }
                }
                player->vx += wx * dt;
                player->vy += (spec.gravity * g_scale + wy) * dt;
            }
            prev_dash = key_dash;

            player->x += player->vx * dt;
            player->y += player->vy * dt;
            if (player->x < 0) player->x = 0;
            if (player->x + player->w > world_w) player->x = world_w - player->w;

            double floor_y = world_h - player->h - 12.0;
            if (player->y >= floor_y) {
                player->y = floor_y;
                player->vy = 0;
                player->is_jumping = false;
                player->coyote_timer = 0.12;
                player->can_double_jump = true;
            }

            auto apply_dmg = [&](double dmg) {
                if (player->invuln_timer > 0 || player->shield_timer > 0) return;
                player->health -= dmg;
                player->invuln_timer = 1.0;
                player->vy = -260.0;
                spawn_burst(player->x + player->w * 0.5, player->y + player->h * 0.5, 0xFFEF4444u, 14);
                if (player->health <= 0) {
                    lives--;
                    if (lives > 0) {
                        player->health = player->max_health;
                        player->x = player->spawn_x;
                        player->y = player->spawn_y;
                        player->vx = 0; player->vy = 0;
                    } else {
                        player->health = 0;
                        game_over = true;
                        logs.push_back("[Game Over] Press R to restart.");
                    }
                }
            };

            const DxEntity2DSpec* riding = nullptr;
            for (auto& other : spec.entities_2d) {
                if (other.is_player) continue;
                if (other.type == "platform" || other.type == "moving_platform") {
                    if (player->vy >= 0 &&
                        player->x + player->w > other.x && player->x < other.x + other.w &&
                        player->y + player->h >= other.y && player->y + player->h <= other.y + other.h + 18.0) {
                        player->y = other.y - player->h;
                        player->vy = 0;
                        player->is_jumping = false;
                        player->coyote_timer = 0.12;
                        player->can_double_jump = true;
                        if (other.type == "moving_platform") riding = &other;
                    }
                } else if (other.type == "breakable" && !other.broken) {
                    if (player->x + player->w > other.x && player->x < other.x + other.w &&
                        player->y + player->h > other.y && player->y < other.y + other.h) {
                        if (player->dash_timer > 0 || player->overdrive) {
                            other.broken = true;
                            other.alive = false;
                            score += static_cast<int>(other.points > 0 ? other.points : 100);
                            spawn_burst(other.x + other.w * 0.5, other.y + other.h * 0.5, parse_hex_bgra(other.color, 255), 18);
                        } else if (player->vy >= 0 && (player->y + player->h) <= other.y + 16.0) {
                            player->y = other.y - player->h;
                            player->vy = 0;
                            player->is_jumping = false;
                            player->coyote_timer = 0.12;
                        } else {
                            if (player->x + player->w * 0.5 < other.x + other.w * 0.5) player->x = other.x - player->w;
                            else player->x = other.x + other.w;
                            player->vx = 0;
                        }
                    }
                } else if (other.type == "checkpoint" && !other.activated) {
                    if (player->x + player->w > other.x && player->x < other.x + other.w &&
                        player->y + player->h > other.y && player->y < other.y + other.h) {
                        other.activated = true;
                        other.pulse = 1.0;
                        player->spawn_x = other.x;
                        player->spawn_y = other.y - 10.0;
                        player->health = std::min(player->max_health, player->health + 25.0);
                        spawn_burst(other.x + 14.0, other.y + 20.0, 0xFF4ADE80u, 16);
                        logs.push_back("[Checkpoint] " + (other.label.empty() ? "SAVED" : other.label));
                    }
                } else if (other.type == "teleporter" && player->teleport_cd <= 0) {
                    if (player->x + player->w > other.x && player->x < other.x + other.w &&
                        player->y + player->h > other.y && player->y < other.y + other.h) {
                        spawn_burst(player->x + player->w * 0.5, player->y + player->h * 0.5, parse_hex_bgra(other.color, 255), 14);
                        player->x = other.to_x;
                        player->y = other.to_y;
                        player->vy = -120.0;
                        player->teleport_cd = 1.1;
                        spawn_burst(player->x + player->w * 0.5, player->y + player->h * 0.5, parse_hex_bgra(other.color, 255), 16);
                    }
                } else if (other.type == "orb") {
                    double dist = std::hypot((player->x + player->w * 0.5) - other.x, (player->y + player->h * 0.5) - other.y);
                    if (dist < other.radius + 26.0 && (key_jump || key_up)) {
                        player->vy = -std::abs(other.power > 0 ? other.power : 480.0);
                        player->is_jumping = true;
                        player->can_double_jump = true;
                        other.pulse = 1.0;
                        spawn_burst(other.x, other.y, 0xFFFACC15u, 14);
                    }
                } else if (other.type == "jump_pad") {
                    if (player->x + player->w > other.x && player->x < other.x + other.w &&
                        player->y + player->h >= other.y && player->y + player->h <= other.y + other.h + 12.0 && player->vy >= 0) {
                        player->vy = -std::abs(other.power > 0 ? other.power : 650.0);
                        player->is_jumping = true;
                        player->can_double_jump = true;
                        other.pulse = 1.0;
                    }
                } else if ((other.type == "coin" || other.type == "ring") && !other.collected) {
                    double dx = (player->x + player->w * 0.5) - other.x;
                    double dy = (player->y + player->h * 0.5) - other.y;
                    if (dx * dx + dy * dy < 900.0) {
                        other.collected = true;
                        score += static_cast<int>(other.points > 0 ? other.points : 100);
                        spawn_burst(other.x, other.y, 0xFFFACC15u, 10);
                    }
                } else if (other.type == "heart" && !other.collected) {
                    double dist = std::hypot((player->x + player->w * 0.5) - other.x, (player->y + player->h * 0.5) - other.y);
                    if (dist < other.radius + 20.0) {
                        other.collected = true;
                        player->health = std::min(player->max_health, player->health + other.health);
                        spawn_burst(other.x, other.y, 0xFF10B981u, 12);
                    }
                } else if (other.type == "powerup" && !other.collected) {
                    double dist = std::hypot((player->x + player->w * 0.5) - other.x, (player->y + player->h * 0.5) - other.y);
                    if (dist < 30.0) {
                        other.collected = true;
                        if (other.state == "shield") player->shield_timer = 8.0;
                        else player->overdrive = true;
                        spawn_burst(other.x, other.y, parse_hex_bgra(other.color, 255), 14);
                    }
                } else if (other.type == "spike") {
                    if (player->x + player->w > other.x + 4 && player->x < other.x + other.w - 4 &&
                        player->y + player->h >= other.y + 6 && player->y <= other.y + other.h) {
                        apply_dmg(other.damage);
                    }
                } else if (other.type == "laser_hazard" && other.active) {
                    if (player->x + player->w > other.x && player->x < other.x + other.w &&
                        player->y + player->h > other.y && player->y < other.y + other.h && player->dash_timer <= 0) {
                        apply_dmg(other.damage);
                    }
                } else if (other.type == "saw") {
                    double dist = std::hypot((player->x + player->w * 0.5) - other.x, (player->y + player->h * 0.5) - other.y);
                    if (dist < other.radius + 16.0) apply_dmg(other.damage);
                } else if ((other.type == "enemy" || other.type == "boss") && other.alive) {
                    if (player->x + player->w > other.x && player->x < other.x + other.w &&
                        player->y + player->h > other.y && player->y < other.y + other.h) {
                        if (player->vy > 0 && (player->y + player->h) <= other.y + 22.0) {
                            other.health -= (other.type == "boss" ? 90.0 : 100.0);
                            player->vy = -340.0;
                            player->can_double_jump = true;
                            if (other.health <= 0) {
                                other.alive = false;
                                int pts = (other.type == "boss") ? 1000 : 250;
                                score += pts;
                                spawn_burst(other.x + other.w * 0.5, other.y + other.h * 0.5, parse_hex_bgra(other.color, 255), 20);
                            }
                        } else {
                            apply_dmg(other.type == "boss" ? 35.0 : 25.0);
                        }
                    }
                } else if (other.type == "portal" && !game_won) {
                    if (player->x + player->w > other.x && player->x < other.x + other.w &&
                        player->y + player->h > other.y && player->y < other.y + other.h) {
                        game_won = true;
                        score += 500;
                        spawn_burst(other.x + other.w * 0.5, other.y + other.h * 0.5, 0xFFA855F7u, 28);
                        logs.push_back("[Victory] Stage cleared! Score: " + std::to_string(score));
                    }
                }
            }
            if (riding) {
                player->x += riding->vx * dt;
                player->y += riding->vy * dt;
            }

            if (world_w > view_w) {
                double target_cam = std::clamp(player->x - view_w * 0.42, 0.0, world_w - view_w);
                cam_x += (target_cam - cam_x) * 0.14;
            } else {
                cam_x = 0.0;
            }
        }

        // 3. Update & collide bullets
        for (auto& b : bullets) {
            b.x += b.vx * dt;
            b.y += b.vy * dt;
            b.ttl -= dt;
            if (b.ttl <= 0) continue;
            if (b.from_player) {
                for (auto& e : spec.entities_2d) {
                    if (!e.alive) continue;
                    if ((e.type == "enemy" || e.type == "boss") &&
                        b.x + b.radius > e.x && b.x - b.radius < e.x + e.w &&
                        b.y + b.radius > e.y && b.y - b.radius < e.y + e.h) {
                        e.health -= b.damage;
                        b.ttl = 0;
                        spawn_burst(b.x, b.y, b.color, 6);
                        if (e.health <= 0) {
                            e.alive = false;
                            score += (e.type == "boss") ? 1000 : 200;
                            spawn_burst(e.x + e.w * 0.5, e.y + e.h * 0.5, parse_hex_bgra(e.color, 255), 18);
                        }
                        break;
                    } else if (e.type == "breakable" && !e.broken &&
                               b.x + b.radius > e.x && b.x - b.radius < e.x + e.w &&
                               b.y + b.radius > e.y && b.y - b.radius < e.y + e.h) {
                        e.health -= b.damage;
                        b.ttl = 0;
                        spawn_burst(b.x, b.y, parse_hex_bgra(e.color, 255), 8);
                        if (e.health <= 0) {
                            e.broken = true;
                            e.alive = false;
                            score += static_cast<int>(e.points > 0 ? e.points : 100);
                            spawn_burst(e.x + e.w * 0.5, e.y + e.h * 0.5, parse_hex_bgra(e.color, 255), 16);
                        }
                        break;
                    } else if ((e.type == "platform" || e.type == "moving_platform") &&
                               b.x + b.radius > e.x && b.x - b.radius < e.x + e.w &&
                               b.y + b.radius > e.y && b.y - b.radius < e.y + e.h) {
                        b.ttl = 0;
                        break;
                    }
                }
            } else if (player && !game_over) {
                if (b.x + b.radius > player->x && b.x - b.radius < player->x + player->w &&
                    b.y + b.radius > player->y && b.y - b.radius < player->y + player->h) {
                    b.ttl = 0;
                    if (player->invuln_timer <= 0 && player->shield_timer <= 0) {
                        player->health -= b.damage;
                        player->invuln_timer = 0.8;
                        if (player->health <= 0) {
                            lives--;
                            if (lives > 0) {
                                player->health = player->max_health;
                                player->x = player->spawn_x;
                                player->y = player->spawn_y;
                            } else {
                                player->health = 0;
                                game_over = true;
                            }
                        }
                    }
                }
            }
        }
        bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
                                     [](const StageBullet& b) { return b.ttl <= 0; }),
                      bullets.end());

        // Update particles
        for (size_t i = 0; i < particles.size();) {
            particles[i].x += particles[i].vx * dt;
            particles[i].y += particles[i].vy * dt;
            particles[i].vy += 240.0 * dt;
            particles[i].life -= dt;
            if (particles[i].life <= 0) particles.erase(particles.begin() + i);
            else ++i;
        }

        // 4. Draw gravity zones first (background outlines)
        for (const auto& e : spec.entities_2d) {
            if (e.type != "gravity_zone") continue;
            int ex = static_cast<int>((e.x - cam_x) * sx);
            int ey = static_cast<int>(e.y * sy);
            int ew = std::max(8, static_cast<int>(e.w * sx));
            int eh = std::max(8, static_cast<int>(e.h * sy));
            if (ex + ew < 0 || ex >= fb_w) continue;
            uint32_t col = parse_hex_bgra(e.color, 255);
            uint32_t dim = shade_bgra(col, 0.25);
            lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex, ey, ew, 2, col);
            lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex, ey + eh - 2, ew, 2, col);
            lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex, ey, 2, eh, col);
            lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex + ew - 2, ey, 2, eh, col);
            lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex + 4, ey + 4, std::max(1, ew - 8), 3, dim);
        }

        // 5. Draw entities via ASM rect fill
        for (const auto& e : spec.entities_2d) {
            if (!e.alive || e.collected || e.broken || e.type == "gravity_zone") continue;
            if (e.type == "laser_hazard" && !e.active) continue;
            int ex = static_cast<int>((e.x - cam_x) * sx);
            int ey = static_cast<int>(e.y * sy);
            int ew = std::max(6, static_cast<int>(e.w * sx));
            int eh = std::max(6, static_cast<int>(e.h * sy));
            if (ex + ew < -20 || ex > fb_w + 20) continue;
            uint32_t col = parse_hex_bgra(e.color, 255);
            if (e.type == "coin" || e.type == "orb" || e.type == "heart" || e.type == "saw") {
                int r = std::max(6, static_cast<int>(e.radius * sx));
                uint32_t c = (e.type == "coin") ? 0xFFFACC15u : col;
                lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex - r, ey - r, r * 2, r * 2, c);
                lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex - r / 2, ey - r / 2, std::max(2, r), std::max(2, r), 0xFFFFFFFFu);
            } else if (e.type == "checkpoint") {
                lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex, ey, 4, eh, 0xFFE2E8F0u);
                lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex + 4, ey, std::max(12, ew - 4), eh / 2, e.activated ? 0xFF4ADE80u : col);
            } else if (e.type == "teleporter" || e.type == "portal") {
                lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex, ey, ew, eh, shade_bgra(col, 0.55));
                lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex + 4, ey + 4, std::max(4, ew - 8), std::max(4, eh - 8), col);
                lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex + ew / 3, ey + eh / 4, std::max(4, ew / 3), std::max(4, eh / 2), 0xFFFFFFFFu);
            } else {
                lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex, ey, ew, eh, col);
                if (e.is_player || e.type == "player") {
                    int visor_x = e.facing >= 0 ? (ex + ew / 2) : (ex + 3);
                    lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, visor_x, ey + 5, std::max(4, ew / 2 - 3), 6, 0xFFFFFFFFu);
                    if (e.overdrive) {
                        lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex - 2, ey - 2, ew + 4, 3, 0xFFF59E0Bu);
                    }
                } else if (e.type == "boss" || e.type == "enemy") {
                    double hp_r = std::max(0.0, e.health / std::max(1.0, e.max_health));
                    lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex, ey - 8, ew, 4, 0xFF1E293Bu);
                    lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, ex, ey - 8, static_cast<int>(ew * hp_r), 4, 0xFFEF4444u);
                }
            }
        }

        // 6. Draw bullets & particles
        for (const auto& b : bullets) {
            int bx = static_cast<int>((b.x - cam_x) * sx);
            int by = static_cast<int>(b.y * sy);
            lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, bx - 5, by - 2, 10, 4, b.color);
        }
        for (const auto& pt : particles) {
            int px = static_cast<int>((pt.x - cam_x) * sx);
            int py = static_cast<int>(pt.y * sy);
            lp_asm_fill_rect_bgra32(fb.data(), fb_w, fb_h, px - 2, py - 2, 4, 4, pt.color);
        }
    }

    void step_and_render_3d(double dt) {
        if (key_left) cam_yaw -= 1.4 * dt;
        if (key_right) cam_yaw += 1.4 * dt;
        if (key_up) cam_pitch = std::min(1.1, cam_pitch + 1.0 * dt);
        if (key_down) cam_pitch = std::max(-0.2, cam_pitch - 1.0 * dt);

        double cy = std::cos(cam_yaw), sy = std::sin(cam_yaw);
        double cp = std::cos(cam_pitch), sp = std::sin(cam_pitch);
        double cam_dist = 18.0;
        double cx = -sy * cp * cam_dist;
        double cy_pos = 4.5 + sp * cam_dist;
        double cz = -cy * cp * cam_dist;
        double tx = 0.0, ty = 1.5, tz = 6.0;

        double fx = tx - cx, fy = ty - cy_pos, fz = tz - cz;
        double fl = std::hypot(fx, std::hypot(fy, fz));
        if (fl < 1e-6) fl = 1.0;
        fx /= fl; fy /= fl; fz /= fl;

        double rx = fz, ry = 0.0, rz = -fx;
        double rl = std::hypot(rx, rz);
        if (rl < 1e-6) rl = 1.0;
        rx /= rl; rz /= rl;

        double ux = ry * fz - rz * fy;
        double uy = rz * fx - rx * fz;
        double uz = rx * fy - ry * fx;

        double fov_scale = (fb_h * 0.5) / std::tan(60.0 * 0.5 * 3.14159265 / 180.0);

        auto project = [&](double wx, double wy, double wz, double& ox, double& oy, double& oz) -> bool {
            double vx = wx - cx, vy = wy - cy_pos, vz = wz - cz;
            double cam_z = vx * fx + vy * fy + vz * fz;
            if (cam_z <= 0.4) return false;
            double cam_x = vx * rx + vy * ry + vz * rz;
            double cam_y = vx * ux + vy * uy + vz * uz;
            ox = fb_w * 0.5 + (cam_x / cam_z) * fov_scale;
            oy = fb_h * 0.5 - (cam_y / cam_z) * fov_scale;
            oz = cam_z;
            return true;
        };

        // Ground cyber grid
        uint32_t grid_col = shade_bgra(parse_hex_bgra(spec.primary_color, 255), 0.42);
        for (int g = -24; g <= 24; g += 4) {
            double x0, y0, z0, x1, y1, z1;
            if (project(g, 0, -10, x0, y0, z0) && project(g, 0, 42, x1, y1, z1)) {
                draw_line_bgra(fb.data(), fb_w, fb_h, static_cast<int>(x0), static_cast<int>(y0),
                               static_cast<int>(x1), static_cast<int>(y1), grid_col);
            }
            if (project(-24, 0, g + 16, x0, y0, z0) && project(24, 0, g + 16, x1, y1, z1)) {
                draw_line_bgra(fb.data(), fb_w, fb_h, static_cast<int>(x0), static_cast<int>(y0),
                               static_cast<int>(x1), static_cast<int>(y1), grid_col);
            }
        }

        struct Tri3D {
            double z;
            double x0, y0, x1, y1, x2, y2;
            uint32_t col;
        };
        std::vector<Tri3D> tris;

        static const std::array<std::array<double, 3>, 8> kCubeVerts = {{
            {{-0.5, -0.5, -0.5}}, {{0.5, -0.5, -0.5}}, {{0.5, 0.5, -0.5}}, {{-0.5, 0.5, -0.5}},
            {{-0.5, -0.5,  0.5}}, {{0.5, -0.5,  0.5}}, {{0.5, 0.5,  0.5}}, {{-0.5, 0.5,  0.5}}
        }};
        static const int kCubeTris[12][3] = {
            {0,1,2},{0,2,3}, {4,6,5},{4,7,6},
            {0,4,5},{0,5,1}, {3,2,6},{3,6,7},
            {1,5,6},{1,6,2}, {0,3,7},{0,7,4}
        };

        for (auto& e : spec.entities_3d) {
            if (!e.alive || e.collected) continue;
            if (e.type == "crystal" || e.type == "ring") {
                e.rot_y += 65.0 * dt;
            } else if (e.type == "enemy" && e.max_pos > e.min_pos) {
                e.x += e.dir * e.speed * dt;
                if (e.x < e.min_pos) { e.x = e.min_pos; e.dir = 1.0; }
                if (e.x > e.max_pos) { e.x = e.max_pos; e.dir = -1.0; }
            }

            uint32_t base_col = parse_hex_bgra(e.color, 255);
            double ang = (e.rot_y * 3.14159265 / 180.0);
            double ca = std::cos(ang), sa = std::sin(ang);

            if (!e.verts.empty() && !e.faces.empty()) {
                std::vector<std::array<double, 3>> wv(e.verts.size());
                std::vector<std::array<double, 3>> pv(e.verts.size());
                std::vector<bool> ok(e.verts.size(), false);
                for (size_t i = 0; i < e.verts.size(); ++i) {
                    double lx = e.verts[i][0] * e.scx;
                    double ly = e.verts[i][1] * e.scy;
                    double lz = e.verts[i][2] * e.scz;
                    wv[i] = {e.x + lx * ca + lz * sa, e.y + ly, e.z - lx * sa + lz * ca};
                    ok[i] = project(wv[i][0], wv[i][1], wv[i][2], pv[i][0], pv[i][1], pv[i][2]);
                }
                for (const auto& f : e.faces) {
                    if (f.size() < 3) continue;
                    int i0 = f[0], i1 = f[1], i2 = f[2];
                    if (i0 < 0 || i1 < 0 || i2 < 0 ||
                        static_cast<size_t>(i0) >= ok.size() ||
                        static_cast<size_t>(i1) >= ok.size() ||
                        static_cast<size_t>(i2) >= ok.size()) continue;
                    if (!ok[i0] || !ok[i1] || !ok[i2]) continue;
                    double dz = (pv[i0][2] + pv[i1][2] + pv[i2][2]) / 3.0;
                    tris.push_back({dz, pv[i0][0], pv[i0][1], pv[i1][0], pv[i1][1], pv[i2][0], pv[i2][1], shade_bgra(base_col, 0.85)});
                }
            } else {
                double sx_v = (e.sx > 0 ? e.sx : e.radius * 1.6) * e.scx;
                double sy_v = (e.sy > 0 ? e.sy : e.radius * 1.6) * e.scy;
                double sz_v = (e.sz > 0 ? e.sz : e.radius * 1.6) * e.scz;
                std::array<std::array<double, 3>, 8> wv{}, pv{};
                std::array<bool, 8> ok{};
                for (int i = 0; i < 8; ++i) {
                    double lx = kCubeVerts[i][0] * sx_v;
                    double ly = kCubeVerts[i][1] * sy_v;
                    double lz = kCubeVerts[i][2] * sz_v;
                    wv[i] = {e.x + lx * ca + lz * sa, e.y + ly, e.z - lx * sa + lz * ca};
                    ok[i] = project(wv[i][0], wv[i][1], wv[i][2], pv[i][0], pv[i][1], pv[i][2]);
                }
                for (int t = 0; t < 12; ++t) {
                    int i0 = kCubeTris[t][0], i1 = kCubeTris[t][1], i2 = kCubeTris[t][2];
                    if (!ok[i0] || !ok[i1] || !ok[i2]) continue;
                    double ax = wv[i1][0] - wv[i0][0], ay = wv[i1][1] - wv[i0][1], az = wv[i1][2] - wv[i0][2];
                    double bx = wv[i2][0] - wv[i0][0], by = wv[i2][1] - wv[i0][1], bz = wv[i2][2] - wv[i0][2];
                    double nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
                    double nl = std::hypot(nx, std::hypot(ny, nz));
                    if (nl > 1e-6) { nx /= nl; ny /= nl; nz /= nl; }
                    double lit = 0.40 + std::max(0.0, nx * 0.35 + ny * 0.80 - nz * 0.45) * 0.60;
                    double dz = (pv[i0][2] + pv[i1][2] + pv[i2][2]) / 3.0;
                    tris.push_back({dz, pv[i0][0], pv[i0][1], pv[i1][0], pv[i1][1], pv[i2][0], pv[i2][1], shade_bgra(base_col, lit)});
                }
            }
        }

        std::sort(tris.begin(), tris.end(), [](const Tri3D& a, const Tri3D& b) { return a.z > b.z; });
        for (const auto& t : tris) {
            fill_triangle_bgra(fb.data(), fb_w, fb_h, t.x0, t.y0, t.x1, t.y1, t.x2, t.y2, t.col);
        }
    }
};

void play_pcm_tone_macos(double freq_hz, double duration_ms) {
    if (freq_hz <= 20.0 || duration_ms <= 5.0) return;
    const uint32_t sampleRate = 22050;
    const uint32_t numSamples = static_cast<uint32_t>((sampleRate * std::min(1500.0, duration_ms)) / 1000.0);
    const uint32_t dataSize = numSamples * sizeof(int16_t);
    const uint32_t riffSize = 36 + dataSize;

    std::vector<uint8_t> wav(44 + dataSize, 0);
    std::memcpy(&wav[0], "RIFF", 4);
    std::memcpy(&wav[4], &riffSize, 4);
    std::memcpy(&wav[8], "WAVEfmt ", 8);
    uint32_t fmtSize = 16;
    uint16_t audioFmt = 1, channels = 1, blockAlign = 2, bits = 16;
    uint32_t byteRate = sampleRate * 2;
    std::memcpy(&wav[16], &fmtSize, 4);
    std::memcpy(&wav[20], &audioFmt, 2);
    std::memcpy(&wav[22], &channels, 2);
    std::memcpy(&wav[24], &sampleRate, 4);
    std::memcpy(&wav[28], &byteRate, 4);
    std::memcpy(&wav[32], &blockAlign, 2);
    std::memcpy(&wav[34], &bits, 2);
    std::memcpy(&wav[36], "data", 4);
    std::memcpy(&wav[40], &dataSize, 4);

    int16_t* pcm = reinterpret_cast<int16_t*>(&wav[44]);
    for (uint32_t i = 0; i < numSamples; ++i) {
        double env = 1.0 - (static_cast<double>(i) / std::max<uint32_t>(1, numSamples));
        double sample = std::sin(2.0 * 3.141592653589793 * freq_hz * (static_cast<double>(i) / sampleRate));
        pcm[i] = static_cast<int16_t>(sample * env * 9000.0);
    }

    NSData* data = [NSData dataWithBytes:wav.data() length:wav.size()];
    NSSound* snd = [[NSSound alloc] initWithData:data];
    if (snd) {
        [snd play];
    }
}

} // namespace
} // namespace mac_native
} // namespace looping

@interface LoopingMacFlippedView : NSView
@end
@implementation LoopingMacFlippedView
- (BOOL)isFlipped { return YES; }
@end

@interface LoopingMacCanvasView : NSView
@property (nonatomic, assign) looping::mac_native::StageSimState* sim;
@property (nonatomic, assign) BOOL dragging;
@property (nonatomic, assign) NSPoint lastDrag;
@end

@implementation LoopingMacCanvasView

- (BOOL)acceptsFirstResponder {
    return YES;
}

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];
    if (!_sim || _sim->fb.empty()) return;

    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
    CGDataProviderRef provider = CGDataProviderCreateWithData(
        nullptr,
        _sim->fb.data(),
        _sim->fb.size() * sizeof(uint32_t),
        nullptr
    );
    CGImageRef img = CGImageCreate(
        static_cast<size_t>(_sim->fb_w),
        static_cast<size_t>(_sim->fb_h),
        8, 32,
        static_cast<size_t>(_sim->fb_w) * 4,
        cs,
        kCGBitmapByteOrder32Little | kCGImageAlphaNoneSkipFirst,
        provider,
        nullptr,
        false,
        kCGRenderingIntentDefault
    );
    if (img) {
        CGContextDrawImage(ctx, self.bounds, img);
        CGImageRelease(img);
    }
    CGDataProviderRelease(provider);
    CGColorSpaceRelease(cs);

    // 2D HUD & Entity Labels Overlay (Cocoa Text)
    BOOL has3D = _sim->spec.is_3d_mode || !_sim->spec.entities_3d.empty();
    if (!has3D) {
        double world_w = std::max(400.0, _sim->spec.world_width);
        double world_h = std::max(240.0, _sim->spec.world_height);
        double sy = static_cast<double>(self.bounds.size.height) / world_h;
        double view_w = std::max(200.0, static_cast<double>(self.bounds.size.width) / std::max(0.1, sy));
        double sx = (world_w <= view_w) ? (static_cast<double>(self.bounds.size.width) / world_w) : sy;
        double sy_draw = static_cast<double>(self.bounds.size.height) / world_h;

        NSDictionary* lblAttrs = @{
            NSFontAttributeName: [NSFont monospacedSystemFontOfSize:10 weight:NSFontWeightBold],
            NSForegroundColorAttributeName: [NSColor colorWithWhite:0.95 alpha:0.92]
        };
        for (const auto& e : _sim->spec.entities_2d) {
            if (!e.alive || e.collected || e.broken) continue;
            if (e.label.empty() && e.name.empty()) continue;
            if (e.type == "platform" || e.type == "moving_platform") continue;
            double wx = (e.x - _sim->cam_x) * sx;
            if (wx < -80 || wx > self.bounds.size.width + 80) continue;
            double wy = self.bounds.size.height - (e.y * sy_draw) + 4.0;
            std::string txt = !e.label.empty() ? e.label : e.name;
            NSString* nsTxt = [NSString stringWithUTF8String:txt.c_str()];
            if (nsTxt) [nsTxt drawAtPoint:NSMakePoint(wx, std::min(self.bounds.size.height - 20.0, wy)) withAttributes:lblAttrs];
        }

        double hp = 100.0;
        for (const auto& e : _sim->spec.entities_2d) {
            if (e.is_player || e.type == "player") { hp = e.health; break; }
        }
        NSString* scName = [NSString stringWithUTF8String:_sim->spec.scenario_name.c_str()] ?: @"Stage 2D";
        NSString* hudStr = [NSString stringWithFormat:@"SCORE: %d   |   HP: %.0f   |   LIVES: %d   |   %@",
                            _sim->score, std::max(0.0, hp), _sim->lives, scName];
        NSDictionary* hudAttrs = @{
            NSFontAttributeName: [NSFont monospacedSystemFontOfSize:12 weight:NSFontWeightBold],
            NSForegroundColorAttributeName: [NSColor whiteColor]
        };
        [hudStr drawAtPoint:NSMakePoint(12, self.bounds.size.height - 24) withAttributes:hudAttrs];

        NSDictionary* hintAttrs = @{
            NSFontAttributeName: [NSFont monospacedSystemFontOfSize:10 weight:NSFontWeightRegular],
            NSForegroundColorAttributeName: [NSColor colorWithWhite:0.78 alpha:0.85]
        };
        [@"A/D Move • W/Space Double Jump • Z/X/F Shoot • K/Shift Dash • [/] Stage • R Reset"
            drawAtPoint:NSMakePoint(12, 8) withAttributes:hintAttrs];

        if (_sim->game_won || _sim->game_over) {
            NSString* banner = _sim->game_won
                ? [NSString stringWithFormat:@"STAGE CLEARED! SCORE: %d (Press R to Restart)", _sim->score]
                : @"GAME OVER (Press R to Restart)";
            NSDictionary* banAttrs = @{
                NSFontAttributeName: [NSFont systemFontOfSize:20 weight:NSFontWeightHeavy],
                NSForegroundColorAttributeName: (_sim->game_won ? [NSColor systemGreenColor] : [NSColor systemRedColor])
            };
            NSSize bsz = [banner sizeWithAttributes:banAttrs];
            [banner drawAtPoint:NSMakePoint((self.bounds.size.width - bsz.width) * 0.5,
                                            (self.bounds.size.height - bsz.height) * 0.5)
                 withAttributes:banAttrs];
        }
    }
}

- (void)keyDown:(NSEvent*)event {
    if (!_sim) return;
    unsigned short kc = [event keyCode];
    NSString* chars = [[event charactersIgnoringModifiers] lowercaseString];
    if (kc == 123 || [chars isEqualToString:@"a"]) _sim->key_left = true;
    if (kc == 124 || [chars isEqualToString:@"d"]) _sim->key_right = true;
    if (kc == 126 || [chars isEqualToString:@"w"]) { _sim->key_up = true; _sim->key_jump = true; }
    if (kc == 125 || [chars isEqualToString:@"s"]) _sim->key_down = true;
    if (kc == 49 || [chars isEqualToString:@" "]) _sim->key_jump = true;
    if ([chars isEqualToString:@"f"] || [chars isEqualToString:@"j"] ||
        [chars isEqualToString:@"z"] || [chars isEqualToString:@"x"]) _sim->key_shoot = true;
    if ([chars isEqualToString:@"k"] || [chars isEqualToString:@"b"] ||
        ([event modifierFlags] & NSEventModifierFlagShift)) _sim->key_dash = true;
    if ([chars isEqualToString:@"r"]) _sim->reset_stage();
    if ([chars isEqualToString:@"["] && !_sim->spec.stage_presets.empty()) {
        int n = static_cast<int>(_sim->spec.stage_presets.size());
        _sim->activate_preset((_sim->active_preset_idx - 1 + n) % n);
    }
    if ([chars isEqualToString:@"]"] && !_sim->spec.stage_presets.empty()) {
        int n = static_cast<int>(_sim->spec.stage_presets.size());
        _sim->activate_preset((_sim->active_preset_idx + 1) % n);
    }
    if (chars.length == 1) {
        unichar ch = [chars characterAtIndex:0];
        if (ch >= '1' && ch <= '9') {
            int idx = static_cast<int>(ch - '1');
            if (idx < static_cast<int>(_sim->spec.stage_presets.size())) {
                _sim->activate_preset(idx);
            }
        }
    }
}

- (void)keyUp:(NSEvent*)event {
    if (!_sim) return;
    unsigned short kc = [event keyCode];
    NSString* chars = [[event charactersIgnoringModifiers] lowercaseString];
    if (kc == 123 || [chars isEqualToString:@"a"]) _sim->key_left = false;
    if (kc == 124 || [chars isEqualToString:@"d"]) _sim->key_right = false;
    if (kc == 126 || [chars isEqualToString:@"w"]) { _sim->key_up = false; _sim->key_jump = false; }
    if (kc == 125 || [chars isEqualToString:@"s"]) _sim->key_down = false;
    if (kc == 49 || [chars isEqualToString:@" "]) _sim->key_jump = false;
    if ([chars isEqualToString:@"f"] || [chars isEqualToString:@"j"] ||
        [chars isEqualToString:@"z"] || [chars isEqualToString:@"x"]) _sim->key_shoot = false;
    if ([chars isEqualToString:@"k"] || [chars isEqualToString:@"b"] ||
        !([event modifierFlags] & NSEventModifierFlagShift)) _sim->key_dash = false;
}

- (void)mouseDown:(NSEvent*)event {
    [[self window] makeFirstResponder:self];
    _dragging = YES;
    _lastDrag = [event locationInWindow];
}

- (void)mouseDragged:(NSEvent*)event {
    if (!_sim || !_dragging) return;
    NSPoint cur = [event locationInWindow];
    _sim->cam_yaw += (cur.x - _lastDrag.x) * 0.01;
    _sim->cam_pitch = std::max(-0.2, std::min(1.1, _sim->cam_pitch + (cur.y - _lastDrag.y) * 0.01));
    _lastDrag = cur;
}

- (void)mouseUp:(NSEvent*)event {
    (void)event;
    _dragging = NO;
}

@end

@interface LoopingMacWindowController : NSObject <NSWindowDelegate>
@property (nonatomic, strong) NSWindow* window;
@property (nonatomic, strong) LoopingMacCanvasView* canvasView;
@property (nonatomic, strong) NSTextView* logTextView;
@property (nonatomic, strong) NSTimer* renderTimer;
@property (nonatomic, assign) looping::mac_native::StageSimState* sim;
@property (nonatomic, assign) int maxFrames;
@property (nonatomic, assign) NSTimeInterval lastTick;
@property (nonatomic, strong) NSMutableArray<NSString*>* buttonActions;
@property (nonatomic, strong) NSMutableArray<NSString*>* buttonSnippets;
@property (nonatomic, strong) NSMutableArray<NSTextField*>* cardBodyLabels;
@property (nonatomic, strong) NSMutableArray<NSSlider*>* sliderViews;
@property (nonatomic, strong) NSMutableArray<NSButton*>* toggleViews;
@end

@implementation LoopingMacWindowController

- (void)appendLog:(NSString*)msg {
    if (!_sim) return;
    _sim->logs.push_back([msg UTF8String] ? [msg UTF8String] : "");
    if (_logTextView) {
        NSString* cur = [_logTextView string] ?: @"";
        NSString* next = cur.length > 0 ? [NSString stringWithFormat:@"%@\n%@", cur, msg] : msg;
        [_logTextView setString:next];
        [_logTextView scrollRangeToVisible:NSMakeRange(next.length, 0)];
    }
}

- (void)refreshReactiveCards {
    if (!_sim) return;
    for (NSUInteger i = 0; i < _cardBodyLabels.count && i < _sim->spec.cards.size(); ++i) {
        const auto& card = _sim->spec.cards[i];
        std::string raw = card.raw_text.empty() ? card.text : card.raw_text;
        std::string resolved = _sim->resolve_template(raw);
        NSString* nsTxt = [NSString stringWithUTF8String:resolved.c_str()] ?: @"";
        [_cardBodyLabels[i] setStringValue:nsTxt];
    }
}

- (void)onTick:(NSTimer*)timer {
    (void)timer;
    if (!_sim) return;
    NSTimeInterval now = [NSDate timeIntervalSinceReferenceDate];
    double dt = (_lastTick > 0) ? (now - _lastTick) : (1.0 / 60.0);
    _lastTick = now;
    _sim->step(dt);
    [_canvasView setNeedsDisplay:YES];
    if (_maxFrames > 0 && _sim->frame_count >= _maxFrames) {
        [_renderTimer invalidate];
        _renderTimer = nil;
        [NSApp terminate:nil];
    }
}

- (void)onPresetClicked:(NSButton*)sender {
    if (!_sim) return;
    NSInteger idx = sender.tag;
    if (_sim->activate_preset(static_cast<int>(idx))) {
        [self appendLog:[NSString stringWithFormat:@"[Stage] Activated preset #%ld", (long)(idx + 1)]];
        looping::mac_native::play_pcm_tone_macos(660.0, 60.0);
        [_window makeFirstResponder:_canvasView];
    }
}

- (void)onDynamicButtonClicked:(NSButton*)sender {
    NSInteger idx = sender.tag;
    if (idx < 0 || idx >= static_cast<NSInteger>(_buttonActions.count)) return;
    NSString* act = _buttonActions[idx];
    NSString* snip = _buttonSnippets[idx];
    [self appendLog:[NSString stringWithFormat:@"[Button] '%@' (action=%@)", sender.title, act]];
    looping::mac_native::play_pcm_tone_macos(587.33, 75.0);

    if (_sim && ([act isEqualToString:@"restart"] || [act isEqualToString:@"reset"])) {
        _sim->reset_stage();
        for (NSUInteger si = 0; si < _sliderViews.count && si < _sim->spec.sliders.size(); ++si) {
            [_sliderViews[si] setDoubleValue:_sim->spec.sliders[si].current_val];
        }
        for (NSUInteger ti = 0; ti < _toggleViews.count && ti < _sim->spec.toggles.size(); ++ti) {
            [_toggleViews[ti] setState:(_sim->spec.toggles[ti].is_checked ? NSControlStateValueOn : NSControlStateValueOff)];
        }
        [self refreshReactiveCards];
        [self appendLog:@"[Reset] Stage and sandbox controls reset to initial values"];
        [_window makeFirstResponder:_canvasView];
        return;
    }

    if (_sim && ([act hasPrefix:@"lz_step"] || [act isEqualToString:@"step"])) {
        for (int k = 0; k < 15; ++k) _sim->step(1.0 / 60.0);
        [_canvasView setNeedsDisplay:YES];
        [self refreshReactiveCards];
        [self appendLog:[NSString stringWithFormat:@"[Step] Simulation stepped (t=%.2fs, score=%d)", _sim->time_sec, _sim->score]];
        [_window makeFirstResponder:_canvasView];
        return;
    }

    if (snip.length > 0 && _sim && !_sim->spec.host_exe.empty()) {
        NSString* hostExe = [NSString stringWithUTF8String:_sim->spec.host_exe.c_str()];
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            NSTask* task = [[NSTask alloc] init];
            [task setExecutableURL:[NSURL fileURLWithPath:hostExe]];
            [task setArguments:@[@"-e", snip]];
            NSPipe* pipe = [NSPipe pipe];
            [task setStandardOutput:pipe];
            [task setStandardError:pipe];
            NSError* err = nil;
            if ([task launchAndReturnError:&err]) {
                [task waitUntilExit];
                NSData* outData = [[pipe fileHandleForReading] readDataToEndOfFile];
                NSString* outStr = [[NSString alloc] initWithData:outData encoding:NSUTF8StringEncoding];
                NSString* trimmed = [outStr stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
                if (trimmed.length > 0) {
                    dispatch_async(dispatch_get_main_queue(), ^{
                        [self appendLog:[NSString stringWithFormat:@"[Exec] %@", trimmed]];
                    });
                }
            }
        });
    }
}

- (void)onSliderChanged:(NSSlider*)sender {
    if (!_sim) return;
    NSInteger idx = sender.tag;
    if (idx >= 0 && idx < static_cast<NSInteger>(_sim->spec.sliders.size())) {
        auto& sl = _sim->spec.sliders[static_cast<size_t>(idx)];
        sl.current_val = [sender doubleValue];
        if (!sl.binding.empty()) _sim->slider_values[sl.binding] = sl.current_val;
        [self refreshReactiveCards];
        [self appendLog:[NSString stringWithFormat:@"[Slider] %s = %.2f", sl.label.c_str(), sl.current_val]];
    }
}

- (void)onToggleChanged:(NSButton*)sender {
    if (!_sim) return;
    NSInteger idx = sender.tag;
    if (idx >= 0 && idx < static_cast<NSInteger>(_sim->spec.toggles.size())) {
        auto& tg = _sim->spec.toggles[static_cast<size_t>(idx)];
        tg.is_checked = ([sender state] == NSControlStateValueOn);
        if (!tg.binding.empty()) _sim->toggle_values[tg.binding] = tg.is_checked;
        if (tg.binding.find("overdrive") != std::string::npos || tg.label.find("Overdrive") != std::string::npos) {
            for (auto& e : _sim->spec.entities_2d) {
                if (e.is_player || e.type == "player") {
                    e.overdrive = tg.is_checked;
                }
            }
        }
        [self refreshReactiveCards];
        [self appendLog:[NSString stringWithFormat:@"[Toggle] %s = %s", tg.label.c_str(), tg.is_checked ? "true" : "false"]];
    }
}

- (void)windowWillClose:(NSNotification*)notification {
    (void)notification;
    [_renderTimer invalidate];
    _renderTimer = nil;
    [NSApp terminate:nil];
}

@end

// =============================================================================
// NativWindow renderer: DrawNative ops + vector paths, paints, type and state
// =============================================================================
namespace looping {
namespace mac_native {
namespace {

struct NwDrawState {
    std::string family;
    std::string weight = "regular";
    std::string align = "left";
    double tracking = 0.0;
    bool italic = false;
    bool shadow = false;
};

NSFontWeight nw_system_weight(const std::string& w) {
    if (w == "thin") return NSFontWeightThin;
    if (w == "light") return NSFontWeightLight;
    if (w == "medium") return NSFontWeightMedium;
    if (w == "semibold") return NSFontWeightSemibold;
    if (w == "bold") return NSFontWeightBold;
    if (w == "heavy") return NSFontWeightHeavy;
    if (w == "black") return NSFontWeightBlack;
    return NSFontWeightRegular;
}

NSInteger nw_manager_weight(const std::string& w) { // NSFontManager uses 0..15, 5 = regular
    if (w == "thin") return 2;
    if (w == "light") return 3;
    if (w == "medium") return 6;
    if (w == "semibold") return 8;
    if (w == "bold") return 9;
    if (w == "heavy") return 10;
    if (w == "black") return 11;
    return 5;
}

// family: "" (system), serif, rounded, mono, an installed family or face name, or a .ttf / .otf path.
NSFont* nw_font(double size, const std::string& weight, const std::string& family, bool italic) {
    const CGFloat fsz = std::max(8.0, size);
    if (family.empty() && !italic) {
        if (weight == "mono") return [NSFont monospacedSystemFontOfSize:fsz weight:NSFontWeightMedium];
        return [NSFont systemFontOfSize:fsz weight:nw_system_weight(weight)];
    }
    static NSMutableDictionary<NSString*, NSFont*>* cache = [NSMutableDictionary dictionary];
    // Animated type sizes would otherwise grow the cache for as long as the window is open.
    if (cache.count > 512) [cache removeAllObjects];
    NSString* key = [NSString stringWithFormat:@"%.2f|%s|%s|%d", fsz, weight.c_str(), family.c_str(), italic ? 1 : 0];
    if (NSFont* hit = cache[key]) return hit;

    NSFont* font = nil;
    NSString* fam = [NSString stringWithUTF8String:family.c_str()] ?: @"";
    NSString* ext = fam.pathExtension.lowercaseString;
    if (family == "serif" || family == "rounded" || family == "mono" || family.empty()) {
        NSFont* base = [NSFont systemFontOfSize:fsz weight:nw_system_weight(weight)];
        NSFontDescriptor* d = base.fontDescriptor;
        if (family == "serif") d = [d fontDescriptorWithDesign:NSFontDescriptorSystemDesignSerif] ?: d;
        if (family == "rounded") d = [d fontDescriptorWithDesign:NSFontDescriptorSystemDesignRounded] ?: d;
        if (family == "mono" || weight == "mono") d = [d fontDescriptorWithDesign:NSFontDescriptorSystemDesignMonospaced] ?: d;
        font = [NSFont fontWithDescriptor:d size:fsz] ?: base;
    } else if ([ext isEqualToString:@"ttf"] || [ext isEqualToString:@"otf"] || [ext isEqualToString:@"ttc"]) {
        NSURL* url = [NSURL fileURLWithPath:fam.stringByExpandingTildeInPath];
        NSArray* descs = CFBridgingRelease(CTFontManagerCreateFontDescriptorsFromURL((__bridge CFURLRef)url));
        if (descs.count > 0) font = [NSFont fontWithDescriptor:(NSFontDescriptor*)descs[0] size:fsz];
    } else {
        font = [[NSFontManager sharedFontManager] fontWithFamily:fam
                                                          traits:italic ? NSItalicFontMask : 0
                                                          weight:nw_manager_weight(weight)
                                                            size:fsz];
        if (!font) font = [NSFont fontWithName:fam size:fsz];
    }
    if (!font) font = [NSFont systemFontOfSize:fsz weight:nw_system_weight(weight)];
    if (italic) font = [[NSFontManager sharedFontManager] convertFont:font toHaveTrait:NSItalicFontMask] ?: font;
    cache[key] = font;
    return font;
}

// Caller releases.
CGPathRef nw_create_path(const std::string& d) CF_RETURNS_RETAINED;
CGPathRef nw_create_path(const std::string& d) {
    CGMutablePathRef p = CGPathCreateMutable();
    for (const auto& s : nw_parse_path(d)) {
        if (s.cmd == 'M') CGPathMoveToPoint(p, nullptr, s.v[0], s.v[1]);
        else if (s.cmd == 'L') CGPathAddLineToPoint(p, nullptr, s.v[0], s.v[1]);
        else if (s.cmd == 'C') CGPathAddCurveToPoint(p, nullptr, s.v[0], s.v[1], s.v[2], s.v[3], s.v[4], s.v[5]);
        else if (s.cmd == 'Z' && !CGPathIsEmpty(p)) CGPathCloseSubpath(p);
    }
    return p;
}

// Paints `box` with a gradient; the caller has already clipped to the shape.
void nw_draw_gradient(CGContextRef ctx, const NwPaint& paint, CGRect box, CGFloat alpha) {
    NSMutableArray* colors = [NSMutableArray array];
    std::vector<CGFloat> locs;
    for (const auto& st : paint.stops) {
        [colors addObject:(__bridge id)nscolor_from_hex(st.first, alpha).CGColor];
        locs.push_back(st.second);
    }
    CGGradientRef g = CGGradientCreateWithColors(nullptr, (__bridge CFArrayRef)colors, locs.data());
    if (!g) return;
    const CGGradientDrawingOptions opts = kCGGradientDrawsBeforeStartLocation | kCGGradientDrawsAfterEndLocation;
    const CGPoint c = CGPointMake(CGRectGetMidX(box), CGRectGetMidY(box));
    if (paint.kind == NwPaint::Radial) {
        CGContextDrawRadialGradient(ctx, g, c, 0, c, std::max(box.size.width, box.size.height) * 0.5, opts);
    } else {
        const double a = paint.angle * M_PI / 180.0, ca = std::cos(a), sa = std::sin(a);
        const double half = std::abs(box.size.width * 0.5 * ca) + std::abs(box.size.height * 0.5 * sa);
        CGContextDrawLinearGradient(ctx, g, CGPointMake(c.x - ca * half, c.y - sa * half),
                                    CGPointMake(c.x + ca * half, c.y + sa * half), opts);
    }
    CGGradientRelease(g);
}

// Fills or strokes a path with a solid color or a gradient.
void nw_paint_path(CGContextRef ctx, CGPathRef path, const std::string& raw, bool stroke, bool shadow) {
    if (raw.empty() || CGPathIsEmpty(path)) return;
    const NwPaint paint = nw_parse_paint(raw);
    if (paint.kind == NwPaint::Solid) {
        CGColorRef c = nscolor_from_hex(paint.stops[0].first, 1.0).CGColor;
        CGContextAddPath(ctx, path);
        if (stroke) { CGContextSetStrokeColorWithColor(ctx, c); CGContextStrokePath(ctx); }
        else        { CGContextSetFillColorWithColor(ctx, c);   CGContextFillPath(ctx); }
        return;
    }
    // Clipping would cut the shadow off, so the shape goes through a layer that casts it.
    CGContextSaveGState(ctx);
    if (shadow) CGContextBeginTransparencyLayer(ctx, nullptr);
    CGContextAddPath(ctx, path);
    if (stroke) CGContextReplacePathWithStrokedPath(ctx);
    const CGRect box = CGContextGetPathBoundingBox(ctx);
    if (!CGRectIsEmpty(box)) {
        CGContextClip(ctx);
        nw_draw_gradient(ctx, paint, box, 1.0);
    }
    if (shadow) CGContextEndTransparencyLayer(ctx);
    CGContextRestoreGState(ctx);
}

void nw_fill(NSBezierPath* path, const std::string& raw, CGFloat alpha, bool shadow) {
    if (raw.rfind("linear(", 0) != 0 && raw.rfind("radial(", 0) != 0) {
        [nscolor_from_hex(raw, alpha) setFill];
        [path fill];
        return;
    }
    CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
    CGContextSaveGState(ctx);
    if (shadow) CGContextBeginTransparencyLayer(ctx, nullptr);
    [path addClip];
    nw_draw_gradient(ctx, nw_parse_paint(raw), NSRectToCGRect(path.bounds), alpha);
    if (shadow) CGContextEndTransparencyLayer(ctx);
    CGContextRestoreGState(ctx);
}

CGBlendMode nw_blend_mode(const std::string& m) {
    if (m == "add" || m == "plus") return kCGBlendModePlusLighter;
    if (m == "screen") return kCGBlendModeScreen;
    if (m == "multiply") return kCGBlendModeMultiply;
    if (m == "overlay") return kCGBlendModeOverlay;
    if (m == "difference") return kCGBlendModeDifference;
    if (m == "erase") return kCGBlendModeDestinationOut;
    return kCGBlendModeNormal;
}

// Drawing state and vector ops. Returns false for classic DrawNative ops.
bool nw_draw_op(CGContextRef ctx, const DxDrawOp& op, NwDrawState& st, std::vector<NwDrawState>& stack, CGFloat deviceScale) {
    const std::string& k = op.op;
    if (k == "path") {
        CGPathRef p = nw_create_path(op.text);
        nw_paint_path(ctx, p, op.color1, false, st.shadow);
        if (!op.border_color.empty() && op.value > 0) {
            CGContextSetLineWidth(ctx, op.value);
            CGContextSetLineCap(ctx, kCGLineCapRound);
            CGContextSetLineJoin(ctx, kCGLineJoinRound);
            nw_paint_path(ctx, p, op.border_color, true, st.shadow);
        }
        CGPathRelease(p);
    } else if (k == "arc") {
        if (op.radius <= 0 || op.value <= 0 || op.w == op.h) return true;
        CGMutablePathRef p = CGPathCreateMutable();
        const double sweep = std::clamp(op.h - op.w, -360.0, 360.0);
        CGPathAddRelativeArc(p, nullptr, op.x, op.y, op.radius, op.w * M_PI / 180.0, sweep * M_PI / 180.0);
        CGContextSetLineWidth(ctx, op.value);
        CGContextSetLineCap(ctx, op.flag ? kCGLineCapRound : kCGLineCapButt);
        nw_paint_path(ctx, p, op.color1, true, st.shadow);
        CGPathRelease(p);
    } else if (k == "font") {
        st.family = op.text;
        st.weight = op.extra.empty() ? "regular" : op.extra;
        st.tracking = op.value;
        st.align = op.subtext.empty() ? "left" : op.subtext;
        st.italic = op.flag;
    } else if (k == "push") {
        if (stack.size() < 256) { CGContextSaveGState(ctx); stack.push_back(st); }
    } else if (k == "pop") {
        if (!stack.empty()) { CGContextRestoreGState(ctx); st = stack.back(); stack.pop_back(); }
    } else if (k == "translate") {
        CGContextTranslateCTM(ctx, op.x, op.y);
    } else if (k == "scale") {
        // A zero scale is not invertible and makes CoreGraphics drop everything after it.
        auto safe = [](double v) { return std::abs(v) < 1e-4 ? 1e-4 : v; };
        CGContextScaleCTM(ctx, safe(op.x), safe(op.y));
    } else if (k == "rotate") {
        CGContextTranslateCTM(ctx, op.x, op.y);
        CGContextRotateCTM(ctx, op.value * M_PI / 180.0);
        CGContextTranslateCTM(ctx, -op.x, -op.y);
    } else if (k == "alpha") {
        CGContextSetAlpha(ctx, op.value);
    } else if (k == "blend") {
        CGContextSetBlendMode(ctx, nw_blend_mode(op.text));
    } else if (k == "shadow") {
        st.shadow = !op.color1.empty();
        if (st.shadow) {
            // Shadows ignore the CTM: offsets are device pixels with y pointing up.
            CGContextSetShadowWithColor(ctx, CGSizeMake(op.x * deviceScale, -op.y * deviceScale),
                                        op.radius * deviceScale, nscolor_from_hex(op.color1, 1.0).CGColor);
        } else {
            CGContextSetShadowWithColor(ctx, CGSizeZero, 0, nullptr);
        }
    } else if (k == "clip") {
        if (op.text.empty()) {
            [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(op.x, op.y, op.w, op.h)
                                             xRadius:op.radius yRadius:op.radius] addClip];
        } else {
            CGPathRef p = nw_create_path(op.text);
            if (!CGPathIsEmpty(p)) { CGContextAddPath(ctx, p); CGContextClip(ctx); }
            CGPathRelease(p);
        }
    } else if (k != "hotzone") {
        return false;
    }
    return true;
}

bool nw_needs_alpha(const NativWindowStyle& s) {
    return s.transparent || !s.shape.empty() || !s.material.empty();
}

NSSize nw_base_size(const DirectXWindowSpec& spec) {
    if (spec.style.is_custom()) return NSMakeSize(std::max(1.0, spec.width), std::max(1.0, spec.height));
    return NSMakeSize(std::max(320.0, spec.width), std::max(240.0, spec.height));
}

// Window outline in base coordinates, or nullptr when the window is a plain rectangle.
CGPathRef nw_create_shape(const DirectXWindowSpec& spec) CF_RETURNS_RETAINED;
CGPathRef nw_create_shape(const DirectXWindowSpec& spec) {
    const NSSize b = nw_base_size(spec);
    const CGRect r = CGRectMake(0, 0, b.width, b.height);
    const NativWindowStyle& s = spec.style;
    if (s.shape == "rounded") {
        const CGFloat rad = std::clamp<CGFloat>(s.shape_radius, 0.0, std::min(b.width, b.height) * 0.5);
        return CGPathCreateWithRoundedRect(r, rad, rad, nullptr);
    }
    if (s.shape == "circle") return CGPathCreateWithEllipseInRect(r, nullptr);
    if (s.shape == "path") {
        CGPathRef p = nw_create_path(s.shape_path);
        if (!CGPathIsEmpty(p)) return p;
        CGPathRelease(p);
    }
    return nullptr;
}

// Draws one full frame into the current, flipped NSGraphicsContext.
void nw_render(const DirectXWindowSpec& spec, NSSize size, NSPoint mouse, CGFloat pixelScale, NSString* toastText) {
    CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
    const NSSize base = nw_base_size(spec);
    const CGFloat baseW = base.width, baseH = base.height;
    const CGFloat sx = size.width / baseW, sy = size.height / baseH;
    const CGFloat deviceScale = pixelScale * std::min(sx, sy);

    CGContextSaveGState(ctx);
    if (nw_needs_alpha(spec.style)) {
        CGContextClearRect(ctx, CGRectMake(0, 0, size.width, size.height));
        CGContextScaleCTM(ctx, sx, sy);
        if (CGPathRef shape = nw_create_shape(spec)) {
            CGContextAddPath(ctx, shape);
            CGContextClip(ctx);
            CGPathRelease(shape);
        }
        CGContextSetFillColorWithColor(ctx, nscolor_from_hex(spec.bg_color, 1.0).CGColor);
        CGContextFillRect(ctx, CGRectMake(0, 0, baseW, baseH));
    } else {
        [nscolor_from_hex(spec.bg_color, 1.0) setFill];
        NSRectFill(NSMakeRect(0, 0, size.width, size.height));
        CGContextScaleCTM(ctx, sx, sy);
    }

    NSPoint logicalMouse = NSMakePoint(mouse.x / std::max<CGFloat>(0.1, sx), mouse.y / std::max<CGFloat>(0.1, sy));

    // Script state (transforms, clip, blend...) must not leak into the toast.
    CGContextSaveGState(ctx);
    NwDrawState st;
    std::vector<NwDrawState> stack;
    auto makeFont = [&st](double sz, const std::string& weight) -> NSFont* {
        const bool inherit = (!st.family.empty() || st.italic || st.weight != "regular") &&
                             (weight == "regular" || weight.empty());
        return nw_font(sz, inherit ? st.weight : weight, st.family, st.italic);
    };

    for (const auto& op : spec.draw_ops) {
        if (nw_draw_op(ctx, op, st, stack, deviceScale)) continue;
        if (op.op == "gradient") {
            CGFloat gw = op.w > 0 ? op.w : baseW;
            CGFloat gh = op.h > 0 ? op.h : baseH;
            NSColor* c1 = nscolor_from_hex(op.color1, 1.0);
            NSColor* c2 = nscolor_from_hex(op.color2, 1.0);
            NSGradient* grad = [[NSGradient alloc] initWithStartingColor:c1 endingColor:c2];
            [grad drawInRect:NSMakeRect(op.x, op.y, gw, gh) angle:(op.flag ? 90.0 : 0.0)];
        } else if (op.op == "glow") {
            NSColor* c1 = nscolor_from_hex(op.color1, std::max(0.02, std::min(0.8, op.alpha)));
            NSColor* c2 = nscolor_from_hex(op.color1, 0.0);
            NSGradient* rad = [[NSGradient alloc] initWithStartingColor:c1 endingColor:c2];
            NSRect r = NSMakeRect(op.x - op.radius, op.y - op.radius, op.radius * 2.0, op.radius * 2.0);
            [rad drawInBezierPath:[NSBezierPath bezierPathWithOvalInRect:r] relativeCenterPosition:NSZeroPoint];
        } else if (op.op == "rect" || op.op == "glass") {
            CGFloat a = (op.op == "glass") ? std::max(0.03, std::min(0.95, op.alpha)) : 1.0;
            NSBezierPath* path = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(op.x, op.y, op.w, op.h)
                                                                 xRadius:op.radius yRadius:op.radius];
            nw_fill(path, op.color1, a, st.shadow);
            if (!op.border_color.empty()) {
                [nscolor_from_hex(op.border_color, 1.0) setStroke];
                [path setLineWidth:std::max(1.0, op.value)];
                [path stroke];
            }
        } else if (op.op == "circle") {
            NSBezierPath* oval = [NSBezierPath bezierPathWithOvalInRect:
                NSMakeRect(op.x - op.radius, op.y - op.radius, op.radius * 2.0, op.radius * 2.0)];
            nw_fill(oval, op.color1, 1.0, st.shadow);
            if (!op.border_color.empty()) {
                [nscolor_from_hex(op.border_color, 1.0) setStroke];
                [oval setLineWidth:1.5];
                [oval stroke];
            }
        } else if (op.op == "line") {
            NSBezierPath* ln = [NSBezierPath bezierPath];
            [ln moveToPoint:NSMakePoint(op.x, op.y)];
            [ln lineToPoint:NSMakePoint(op.w, op.h)];
            [nscolor_from_hex(op.color1, 1.0) setStroke];
            [ln setLineWidth:std::max(1.0, op.value)];
            [ln stroke];
        } else if (op.op == "divider") {
            [nscolor_from_hex(op.color1, 1.0) setFill];
            NSRectFill(NSMakeRect(op.x, op.y, op.w > 0 ? op.w : baseW, 1.0));
        } else if (op.op == "navbar") {
            CGFloat nh = op.h > 0 ? op.h : 56.0;
            [nscolor_from_hex(op.color1, 0.96) setFill];
            NSRectFill(NSMakeRect(0, 0, baseW, nh));
            [nscolor_from_hex(op.color2, 0.35) setFill];
            NSRectFill(NSMakeRect(0, nh - 1.0, baseW, 1.0));
            BOOL lightBg = hex_is_light(op.color1);
            NSColor* titleCol = lightBg ? [NSColor colorWithCalibratedWhite:0.08 alpha:1.0] : [NSColor whiteColor];
            NSColor* subCol = lightBg ? [NSColor colorWithCalibratedWhite:0.35 alpha:1.0] : [NSColor colorWithCalibratedWhite:0.68 alpha:1.0];
            NSString* nt = [NSString stringWithUTF8String:op.text.c_str()] ?: @"";
            [nt drawAtPoint:NSMakePoint(20, (nh - 20) * 0.5)
             withAttributes:@{NSFontAttributeName: makeFont(16, "bold"), NSForegroundColorAttributeName: titleCol}];
            if (!op.subtext.empty()) {
                NSString* st = [NSString stringWithUTF8String:op.subtext.c_str()] ?: @"";
                NSDictionary* sa = @{NSFontAttributeName: makeFont(12, "semibold"), NSForegroundColorAttributeName: subCol};
                NSSize sz = [st sizeWithAttributes:sa];
                [st drawAtPoint:NSMakePoint(baseW - sz.width - 20, (nh - sz.height) * 0.5) withAttributes:sa];
            }
        } else if (op.op == "sidebar") {
            CGFloat sw = op.w > 0 ? op.w : 220.0;
            [nscolor_from_hex(op.color1, 0.96) setFill];
            NSRectFill(NSMakeRect(0, op.y, sw, baseH - op.y));
            if (!op.border_color.empty()) {
                [nscolor_from_hex(op.border_color, 1.0) setFill];
                NSRectFill(NSMakeRect(sw - 1.0, op.y, 1.0, baseH - op.y));
            }
        } else if (op.op == "card") {
            NSRect cr = NSMakeRect(op.x, op.y, op.w, op.h);
            NSBezierPath* cp = [NSBezierPath bezierPathWithRoundedRect:cr xRadius:op.radius yRadius:op.radius];
            [nscolor_from_hex(op.color1, 0.95) setFill];
            [cp fill];
            if (!op.border_color.empty()) {
                [nscolor_from_hex(op.border_color, 1.0) setStroke];
                [cp setLineWidth:1.0];
                [cp stroke];
            }
            // Top accent bar
            NSBezierPath* bar = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(op.x + 14, op.y + 12, 34, 4) xRadius:2 yRadius:2];
            [nscolor_from_hex(op.color2, 1.0) setFill];
            [bar fill];
            BOOL lightCard = hex_is_light(op.color1);
            NSColor* tCol = lightCard ? [NSColor colorWithCalibratedWhite:0.08 alpha:1.0] : [NSColor whiteColor];
            NSColor* bCol = lightCard ? [NSColor colorWithCalibratedWhite:0.32 alpha:1.0] : [NSColor colorWithCalibratedWhite:0.74 alpha:1.0];
            NSString* ct = [NSString stringWithUTF8String:unescape_display_text(op.text).c_str()] ?: @"";
            [ct drawInRect:NSMakeRect(op.x + 14, op.y + 24, op.w - 28, 24)
            withAttributes:@{NSFontAttributeName: makeFont(14, "bold"), NSForegroundColorAttributeName: tCol}];
            if (!op.subtext.empty()) {
                NSString* cb = [NSString stringWithUTF8String:unescape_display_text(op.subtext).c_str()] ?: @"";
                [cb drawInRect:NSMakeRect(op.x + 14, op.y + 48, op.w - 28, std::max(20.0, op.h - 58))
                withAttributes:@{NSFontAttributeName: makeFont(12, "regular"), NSForegroundColorAttributeName: bCol}];
            }
        } else if (op.op == "text") {
            NSString* txt = [NSString stringWithUTF8String:unescape_display_text(op.text).c_str()] ?: @"";
            NSMutableDictionary* attrs = [@{
                NSFontAttributeName: makeFont(op.value > 0 ? op.value : 15.0, op.extra),
                NSForegroundColorAttributeName: nscolor_from_hex(nw_parse_paint(op.color1).stops[0].first, 1.0)
            } mutableCopy];
            if (st.tracking != 0.0) attrs[NSKernAttributeName] = @(st.tracking);
            if (st.align != "left") {
                NSMutableParagraphStyle* ps = [[NSMutableParagraphStyle alloc] init];
                ps.alignment = st.align == "center" ? NSTextAlignmentCenter : NSTextAlignmentRight;
                attrs[NSParagraphStyleAttributeName] = ps;
            }
            if (op.w > 0) {
                [txt drawInRect:NSMakeRect(op.x, op.y, op.w, baseH - op.y) withAttributes:attrs];
            } else if (st.align != "left") {
                // Without a box, x is the anchor. Kerning also trails the last glyph, so it is taken out.
                NSSize tsz = [txt sizeWithAttributes:attrs];
                CGFloat tw = tsz.width - st.tracking;
                CGFloat ax = op.x - (st.align == "center" ? tw * 0.5 : tw);
                [txt drawInRect:NSMakeRect(ax, op.y, std::ceil(tsz.width) + 1.0, std::ceil(tsz.height) + 1.0) withAttributes:attrs];
            } else {
                [txt drawAtPoint:NSMakePoint(op.x, op.y) withAttributes:attrs];
            }
        } else if (op.op == "button") {
            NSRect br = NSMakeRect(op.x, op.y, op.w, op.h);
            BOOL hov = NSPointInRect(logicalMouse, br);
            NSBezierPath* bp = [NSBezierPath bezierPathWithRoundedRect:br xRadius:op.radius yRadius:op.radius];
            [nscolor_from_hex(op.color1, hov ? 0.86 : 1.0) setFill];
            [bp fill];
            if (hov) {
                [[NSColor colorWithWhite:1.0 alpha:0.35] setStroke];
                [bp setLineWidth:1.5];
                [bp stroke];
            }
            NSString* bl = [NSString stringWithUTF8String:op.text.c_str()] ?: @"";
            NSDictionary* ba = @{NSFontAttributeName: makeFont(13, "bold"),
                                 NSForegroundColorAttributeName: nscolor_from_hex(op.color2, 1.0)};
            NSSize bsz = [bl sizeWithAttributes:ba];
            [bl drawAtPoint:NSMakePoint(op.x + (op.w - bsz.width) * 0.5, op.y + (op.h - bsz.height) * 0.5) withAttributes:ba];
        } else if (op.op == "badge" || op.op == "chip") {
            NSString* bl = [NSString stringWithUTF8String:op.text.c_str()] ?: @"";
            BOOL isChip = (op.op == "chip");
            NSColor* fillC = isChip ? (op.flag ? nscolor_from_hex(op.color1, 1.0) : [NSColor colorWithWhite:0.5 alpha:0.16])
                                    : nscolor_from_hex(op.color1, 1.0);
            NSColor* txtC = isChip ? (op.flag ? [NSColor colorWithCalibratedRed:0.02 green:0.07 blue:0.1 alpha:1.0]
                                              : nscolor_from_hex(op.color1, 1.0))
                                   : nscolor_from_hex(op.color2, 1.0);
            NSDictionary* ba = @{NSFontAttributeName: makeFont(11, "bold"), NSForegroundColorAttributeName: txtC};
            NSSize bsz = [bl sizeWithAttributes:ba];
            CGFloat pw = bsz.width + 24.0;
            CGFloat ph = isChip ? 30.0 : 24.0;
            NSRect pr = NSMakeRect(op.x, op.y, pw, ph);
            NSBezierPath* pp = [NSBezierPath bezierPathWithRoundedRect:pr xRadius:ph * 0.5 yRadius:ph * 0.5];
            [fillC setFill];
            [pp fill];
            [bl drawAtPoint:NSMakePoint(op.x + 12.0, op.y + (ph - bsz.height) * 0.5) withAttributes:ba];
        } else if (op.op == "progress") {
            NSBezierPath* track = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(op.x, op.y, op.w, op.h) xRadius:op.radius yRadius:op.radius];
            [nscolor_from_hex(op.color2, 1.0) setFill];
            [track fill];
            double ratio = std::max(0.0, std::min(1.0, op.value > 1.0 ? op.value / 100.0 : op.value));
            if (ratio > 0.005) {
                NSBezierPath* fill = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(op.x, op.y, op.w * ratio, op.h) xRadius:op.radius yRadius:op.radius];
                [nscolor_from_hex(op.color1, 1.0) setFill];
                [fill fill];
            }
        } else if (op.op == "avatar") {
            NSRect ar = NSMakeRect(op.x - op.radius, op.y - op.radius, op.radius * 2.0, op.radius * 2.0);
            NSBezierPath* ap = [NSBezierPath bezierPathWithOvalInRect:ar];
            [nscolor_from_hex(op.color1, 1.0) setFill];
            [ap fill];
            NSString* ini = [NSString stringWithUTF8String:op.text.c_str()] ?: @"CS";
            NSDictionary* aa = @{NSFontAttributeName: makeFont(std::max(11.0, op.radius * 0.72), "bold"),
                                 NSForegroundColorAttributeName: nscolor_from_hex(op.color2, 1.0)};
            NSSize sz = [ini sizeWithAttributes:aa];
            [ini drawAtPoint:NSMakePoint(op.x - sz.width * 0.5, op.y - sz.height * 0.5) withAttributes:aa];
        } else if (op.op == "chart_bars") {
            NSBezierPath* bg = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(op.x, op.y, op.w, op.h) xRadius:op.radius yRadius:op.radius];
            [nscolor_from_hex(op.color2, 0.9) setFill];
            [bg fill];
            std::vector<double> vals;
            std::istringstream ss(op.subtext);
            std::string tok;
            double maxv = 1.0;
            while (std::getline(ss, tok, ',')) {
                try {
                    double v = std::stod(tok);
                    vals.push_back(v);
                    if (v > maxv) maxv = v;
                } catch (...) {}
            }
            if (!vals.empty()) {
                double pad = 14.0;
                double gap = 8.0;
                double usableW = std::max(20.0, op.w - pad * 2.0 - gap * (vals.size() - 1));
                double bw = usableW / vals.size();
                double maxBarH = std::max(12.0, op.h - pad * 2.0);
                for (size_t i = 0; i < vals.size(); ++i) {
                    double bh = std::max(4.0, (vals[i] / maxv) * maxBarH);
                    double bx = op.x + pad + i * (bw + gap);
                    double by = op.y + op.h - pad - bh;
                    NSBezierPath* bar = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(bx, by, bw, bh) xRadius:4 yRadius:4];
                    [nscolor_from_hex(op.color1, 0.72 + 0.28 * (vals[i] / maxv)) setFill];
                    [bar fill];
                }
            }
        }
    }

    while (!stack.empty()) { CGContextRestoreGState(ctx); stack.pop_back(); }
    st = NwDrawState();
    CGContextRestoreGState(ctx);

    // Floating Toast if an interactive DrawNative button/chip was clicked
    if (toastText) {
        NSDictionary* ta = @{NSFontAttributeName: makeFont(12, "semibold"), NSForegroundColorAttributeName: [NSColor whiteColor]};
        NSSize tsz = [toastText sizeWithAttributes:ta];
        CGFloat tw = tsz.width + 28.0;
        NSRect tr = NSMakeRect(baseW - tw - 18.0, baseH - 48.0, tw, 32.0);
        NSBezierPath* tp = [NSBezierPath bezierPathWithRoundedRect:tr xRadius:10 yRadius:10];
        [[NSColor colorWithCalibratedRed:0.05 green:0.08 blue:0.15 alpha:0.92] setFill];
        [tp fill];
        [nscolor_from_hex(spec.accent_color, 1.0) setStroke];
        [tp setLineWidth:1.0];
        [tp stroke];
        [toastText drawAtPoint:NSMakePoint(tr.origin.x + 14.0, tr.origin.y + (tr.size.height - tsz.height) * 0.5) withAttributes:ta];
    }

    CGContextRestoreGState(ctx);
}

std::string nw_key_name(NSEvent* event) {
    switch ([event keyCode]) {
        case 123: return "left";
        case 124: return "right";
        case 125: return "down";
        case 126: return "up";
        case 49:  return "space";
        case 36: case 76: return "enter";
        case 48:  return "tab";
        case 51:  return "backspace";
        case 53:  return "escape";
        default: break;
    }
    NSString* ch = [[event charactersIgnoringModifiers] lowercaseString];
    return ch.length > 0 ? std::string([ch UTF8String] ?: "") : "";
}

} // namespace
} // namespace mac_native
} // namespace looping

// Borderless windows refuse keyboard focus by default, and there is no app menu to provide Cmd+W / Cmd+Q.
@interface LoopingNativWindow : NSWindow
@end

@implementation LoopingNativWindow
- (BOOL)canBecomeKeyWindow { return YES; }
- (BOOL)canBecomeMainWindow { return YES; }
- (BOOL)performKeyEquivalent:(NSEvent*)event {
    const NSEventModifierFlags mods = [event modifierFlags] & NSEventModifierFlagDeviceIndependentFlagsMask;
    NSString* ch = [[event charactersIgnoringModifiers] lowercaseString];
    if ((mods & NSEventModifierFlagCommand) && ([ch isEqualToString:@"w"] || [ch isEqualToString:@"q"])) {
        [self close];
        return YES;
    }
    return [super performKeyEquivalent:event];
}
@end

// ── DrawNative / NativWindow view: static scenes, or a live script when `host` is set ──
@interface LoopingDrawNativeView : NSView
@property (nonatomic, assign) looping::DirectXWindowSpec* spec;
@property (nonatomic, assign) looping::NwLiveHost* host;
@property (nonatomic, assign) NSPoint mousePos;
@property (nonatomic, strong) NSString* toastText;
@property (nonatomic, strong) NSTimer* toastTimer;
- (void)pump;
- (void)refresh;
@end

@implementation LoopingDrawNativeView

- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event { (void)event; return _host != nullptr; }

- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    for (NSTrackingArea* a in self.trackingAreas) [self removeTrackingArea:a];
    NSTrackingAreaOptions opts = NSTrackingMouseMoved | NSTrackingMouseEnteredAndExited |
                                 NSTrackingActiveInKeyWindow | NSTrackingInVisibleRect;
    [self addTrackingArea:[[NSTrackingArea alloc] initWithRect:self.bounds options:opts owner:self userInfo:nil]];
}

- (void)resetCursorRects {
    if (!_spec) return;
    const std::string& c = _spec->style.cursor;
    NSCursor* cur = nil;
    if (c == "hidden") {
        NSImage* empty = [[NSImage alloc] initWithSize:NSMakeSize(16, 16)];
        cur = [[NSCursor alloc] initWithImage:empty hotSpot:NSZeroPoint];
    } else if (c == "crosshair") {
        cur = [NSCursor crosshairCursor];
    } else if (c == "hand") {
        cur = [NSCursor pointingHandCursor];
    } else if (c == "text") {
        cur = [NSCursor IBeamCursor];
    }
    if (cur) [self addCursorRect:self.bounds cursor:cur];
}

// View point -> the coordinates the script draws in.
- (NSPoint)logicalPoint:(NSEvent*)event {
    NSPoint pt = [self convertPoint:[event locationInWindow] fromView:nil];
    NSSize base = _spec->style.is_custom() ? looping::mac_native::nw_base_size(*_spec)
                                           : NSMakeSize(std::max(1.0, _spec->width), std::max(1.0, _spec->height));
    return NSMakePoint(pt.x * base.width / std::max<CGFloat>(1.0, self.bounds.size.width),
                       pt.y * base.height / std::max<CGFloat>(1.0, self.bounds.size.height));
}

// Applies what a handler asked for. While a frame handler exists it alone refreshes the picture.
- (void)pump {
    if (!_host || !_host->state) return;
    looping::NwLiveState& st = *_host->state;
    for (const auto& t : st.pending_tones) looping::mac_native::play_pcm_tone_macos(t.first, t.second);
    st.pending_tones.clear();
    if (st.close_requested) { [self.window close]; return; }
    if (!_host->handles("frame")) [self refresh];
}

- (void)refresh {
    const std::string cursor = _spec->style.cursor;
    _host->sync(*_spec);
    if (cursor != _spec->style.cursor) [self.window invalidateCursorRectsForView:self];
    if (std::abs(self.window.alphaValue - _spec->style.opacity) > 0.001) self.window.alphaValue = _spec->style.opacity;
    [self setNeedsDisplay:YES];
}

- (void)pointer:(const char*)kind event:(NSEvent*)event dx:(double)dx dy:(double)dy {
    if (!_host || !_spec) return;
    NSPoint p = [self logicalPoint:event];
    looping::nw_pointer_event(*_host, _spec->draw_ops, kind, p.x, p.y, dx, dy);
    [self pump];
}

- (void)mouseMoved:(NSEvent*)event {
    self.mousePos = [self convertPoint:[event locationInWindow] fromView:nil];
    [self pointer:"move" event:event dx:event.deltaX dy:event.deltaY];
    [self setNeedsDisplay:YES];
}

- (void)mouseDragged:(NSEvent*)event { [self mouseMoved:event]; }
- (void)mouseExited:(NSEvent*)event { [self pointer:"exit" event:event dx:0 dy:0]; }
- (void)mouseUp:(NSEvent*)event { [self pointer:"release" event:event dx:0 dy:0]; }
- (void)scrollWheel:(NSEvent*)event {
    [self pointer:"scroll" event:event dx:event.scrollingDeltaX dy:event.scrollingDeltaY];
}

- (void)mouseDown:(NSEvent*)event {
    if (!_spec) return;
    NSPoint pt = [self logicalPoint:event];
    const looping::DxDrawOp* hit = looping::nw_hit_test(_spec->draw_ops, pt.x, pt.y);
    if (!hit) {
        for (const auto& r : _spec->style.drag_regions) {
            if (r.w <= 0 || r.contains(pt.x, pt.y)) {
                [self.window performWindowDragWithEvent:event];
                return;
            }
        }
    }
    if (_host) {
        [self pointer:"press" event:event dx:0 dy:0];
        return;
    }
    if (!hit || hit->op == "hotzone") return;
    looping::mac_native::play_pcm_tone_macos(660.0, 55.0);
    std::string act = hit->action.empty() ? hit->text : hit->action;
    self.toastText = [NSString stringWithFormat:@"[DrawNative] %@",
                      [NSString stringWithUTF8String:act.c_str()] ?: @"Action"];
    [self.toastTimer invalidate];
    __weak LoopingDrawNativeView* weakSelf = self;
    self.toastTimer = [NSTimer scheduledTimerWithTimeInterval:3.2 repeats:NO block:^(NSTimer* _Nonnull t) {
        (void)t;
        weakSelf.toastText = nil;
        [weakSelf setNeedsDisplay:YES];
    }];
    [self setNeedsDisplay:YES];
}

- (void)sendKey:(NSEvent*)event down:(BOOL)down {
    if (!_host || !_host->state) return;
    looping::NwEvent e;
    e.name = down ? "key" : "keyup";
    e.id = looping::mac_native::nw_key_name(event);
    if (e.id.empty()) return;
    if (down) _host->state->keys.insert(e.id);
    else _host->state->keys.erase(e.id);
    _host->dispatch(e);
    [self pump];
}

- (void)keyDown:(NSEvent*)event {
    [self sendKey:event down:YES];
    if ([event keyCode] == 53 && _spec && _spec->style.escape_closes) [self.window close];
}

- (void)keyUp:(NSEvent*)event { [self sendKey:event down:NO]; }

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];
    if (!_spec) return;
    looping::mac_native::nw_render(*_spec, self.bounds.size, self.mousePos,
                                   self.window.backingScaleFactor > 0 ? self.window.backingScaleFactor : 1.0,
                                   self.toastText);
}

@end

@interface LoopingLiveWindowController : NSObject <NSWindowDelegate>
@property (nonatomic, strong) NSWindow* window;
@property (nonatomic, strong) LoopingDrawNativeView* view;
@property (nonatomic, strong) NSTimer* timer;
@property (nonatomic, assign) looping::NwLiveHost* host;
@property (nonatomic, assign) int maxFrames;
@property (nonatomic, assign) int frames;
@property (nonatomic, assign) NSTimeInterval lastTick;
@property (nonatomic, assign) BOOL closed;
@end

@implementation LoopingLiveWindowController

- (void)onTick:(NSTimer*)t {
    (void)t;
    if (_closed) return;
    NSTimeInterval now = [NSProcessInfo processInfo].systemUptime;
    // A stalled app resumes with a short step instead of a jump. Bounded runs use a fixed step.
    double dt = _maxFrames > 0 ? 1.0 / 60.0 : std::clamp(now - _lastTick, 0.0, 0.1);
    _lastTick = now;
    if (_host->handles("frame")) {
        looping::NwEvent e;
        e.name = "frame";
        e.dx = dt;
        _host->dispatch(e);
        [_view refresh];
    }
    [_view pump];
    if (!_closed && _maxFrames > 0 && ++_frames >= _maxFrames) [_window close];
}

- (void)windowDidResignKey:(NSNotification*)n {
    (void)n;
    if (_host && _host->state) _host->state->keys.clear(); // their keyUp goes to another app
}

- (void)windowWillClose:(NSNotification*)n {
    (void)n;
    if (_closed) return;
    _closed = YES;
    [_timer invalidate];
    looping::NwEvent e;
    e.name = "close";
    _host->dispatch(e);
    [NSApp stop:nil];
    // -stop: only takes effect after the next event.
    [NSApp postEvent:[NSEvent otherEventWithType:NSEventTypeApplicationDefined location:NSZeroPoint modifierFlags:0
                                       timestamp:0 windowNumber:0 context:nil subtype:0 data1:0 data2:0]
             atStart:YES];
}

@end

namespace looping {
namespace mac_native {
namespace {

void nw_place_window(NSWindow* win, const std::string& place) {
    [win center];
    if (place.empty() || place == "center") return;
    const NSRect vis = (win.screen ?: [NSScreen mainScreen]).visibleFrame;
    const NSSize sz = win.frame.size;
    const CGFloat m = 24.0;
    CGFloat x = NSMinX(vis) + m, top = NSMaxY(vis) - m;
    double px = 0, py = 0;
    if (std::sscanf(place.c_str(), "%lf,%lf", &px, &py) == 2) {
        x = NSMinX(vis) + px;
        top = NSMaxY(vis) - py;
    } else {
        if (place.find("right") != std::string::npos) x = NSMaxX(vis) - m - sz.width;
        if (place.find("bottom") != std::string::npos) top = NSMinY(vis) + m + sz.height;
    }
    [win setFrameTopLeftPoint:NSMakePoint(x, top)];
}

NSVisualEffectMaterial nw_material(const std::string& m) {
    if (m == "popover") return NSVisualEffectMaterialPopover;
    if (m == "sidebar") return NSVisualEffectMaterialSidebar;
    if (m == "menu") return NSVisualEffectMaterialMenu;
    if (m == "under") return NSVisualEffectMaterialUnderWindowBackground;
    if (m == "fullscreen") return NSVisualEffectMaterialFullScreenUI;
    return NSVisualEffectMaterialHUDWindow;
}

NSWindow* nw_make_window(DirectXWindowSpec& spec, LoopingDrawNativeView* __strong* outView) {
    const NativWindowStyle& s = spec.style;
    const bool custom = s.is_custom();
    const NSRect frame = NSMakeRect(0, 0, std::max(custom ? 40.0 : 420.0, spec.width),
                                    std::max(custom ? 40.0 : 300.0, spec.height));
    NSWindowStyleMask mask = NSWindowStyleMaskMiniaturizable;
    if (s.is_borderless()) mask |= NSWindowStyleMaskBorderless;
    else mask |= NSWindowStyleMaskTitled | NSWindowStyleMaskClosable;
    if (s.resizable) mask |= NSWindowStyleMaskResizable;
    if (!s.is_borderless() && s.chrome == "minimal") mask |= NSWindowStyleMaskFullSizeContentView;

    LoopingNativWindow* win = [[LoopingNativWindow alloc] initWithContentRect:frame styleMask:mask
                                                                      backing:NSBackingStoreBuffered defer:NO];
    win.releasedWhenClosed = NO;
    win.title = [NSString stringWithUTF8String:spec.title.c_str()] ?: @"Looping Native Window";
    win.acceptsMouseMovedEvents = YES;
    if (s.chrome == "minimal" && !s.is_borderless()) {
        win.titlebarAppearsTransparent = YES;
        win.titleVisibility = NSWindowTitleHidden;
    }
    if (nw_needs_alpha(s)) {
        win.opaque = NO;
        win.backgroundColor = [NSColor clearColor];
    }
    win.hasShadow = s.shadow;
    win.alphaValue = s.opacity;
    if (s.level == "floating") win.level = NSFloatingWindowLevel;
    else if (s.level == "desktop") win.level = kCGDesktopIconWindowLevel;
    if (s.appearance == "dark") win.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    else if (s.appearance == "light") win.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];

    LoopingDrawNativeView* view = [[LoopingDrawNativeView alloc] initWithFrame:frame];
    view.spec = &spec;
    view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    if (s.material.empty()) {
        win.contentView = view;
    } else {
        NSVisualEffectView* fx = [[NSVisualEffectView alloc] initWithFrame:frame];
        fx.material = nw_material(s.material);
        fx.blendingMode = NSVisualEffectBlendingModeBehindWindow;
        fx.state = NSVisualEffectStateActive;
        if (CGPathRef shape = nw_create_shape(spec)) {
            const NSSize base = nw_base_size(spec);
            id boxed = CFBridgingRelease(shape);
            fx.maskImage = [NSImage imageWithSize:frame.size flipped:YES drawingHandler:^BOOL(NSRect r) {
                CGContextRef c = [[NSGraphicsContext currentContext] CGContext];
                CGContextScaleCTM(c, r.size.width / base.width, r.size.height / base.height);
                CGContextAddPath(c, (__bridge CGPathRef)boxed);
                CGContextSetFillColorWithColor(c, [NSColor blackColor].CGColor);
                CGContextFillPath(c);
                return YES;
            }];
        }
        win.contentView = fx;
        [fx addSubview:view];
    }
    nw_place_window(win, s.place);
    [win makeFirstResponder:view];
    *outView = view;
    return win;
}

} // namespace

int run_mac_live_window(const DirectXWindowSpec& initial, NwLiveHost& host, int max_frames) {
    if (!host.state || !host.dispatch || !host.handles || !host.sync) return 1;
    DirectXWindowSpec spec = initial;
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        LoopingDrawNativeView* view = nil;
        NSWindow* win = nw_make_window(spec, &view);
        view.host = &host;
        LoopingLiveWindowController* ctrl = [[LoopingLiveWindowController alloc] init];
        ctrl.window = win;
        ctrl.view = view;
        ctrl.host = &host;
        ctrl.maxFrames = max_frames;
        ctrl.lastTick = [NSProcessInfo processInfo].systemUptime;
        win.delegate = ctrl;

        // First frame before the window shows, so it never opens empty.
        if (host.handles("frame")) {
            NwEvent e;
            e.name = "frame";
            host.dispatch(e);
        }
        [view refresh];
        for (const auto& tn : spec.tones) play_pcm_tone_macos(tn.freq_hz, tn.duration_ms);
        [win makeKeyAndOrderFront:nil];
        [NSApp activateIgnoringOtherApps:YES];
        ctrl.timer = [NSTimer timerWithTimeInterval:1.0 / std::clamp(spec.style.fps, 1.0, 120.0)
                                             target:ctrl selector:@selector(onTick:) userInfo:nil repeats:YES];
        [[NSRunLoop currentRunLoop] addTimer:ctrl.timer forMode:NSRunLoopCommonModes];
        [NSApp run];
        view.host = nullptr;
        view.spec = nullptr;
        win.delegate = nil;
        [win orderOut:nil];
    }
    return 0;
}

bool snapshot_mac_window(const DirectXWindowSpec& spec, const std::string& png_path, double scale,
                         std::vector<uint8_t>* out_rgba) {
    @autoreleasepool {
        scale = std::clamp(scale, 0.25, 4.0);
        const NSSize base = nw_base_size(spec);
        const size_t pw = static_cast<size_t>(std::lround(base.width * scale));
        const size_t ph = static_cast<size_t>(std::lround(base.height * scale));
        if (pw == 0 || ph == 0 || pw > 16384 || ph > 16384) return false;
        CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGContextRef ctx = CGBitmapContextCreate(nullptr, pw, ph, 8, 0, cs,
                                                 static_cast<uint32_t>(kCGImageAlphaPremultipliedLast));
        CGColorSpaceRelease(cs);
        if (!ctx) return false;
        CGContextTranslateCTM(ctx, 0, static_cast<CGFloat>(ph));
        CGContextScaleCTM(ctx, scale, -scale);
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithCGContext:ctx flipped:YES]];
        nw_render(spec, base, NSMakePoint(-1, -1), scale, nil);
        [NSGraphicsContext restoreGraphicsState];
        if (out_rgba) {
            const uint8_t* src = static_cast<const uint8_t*>(CGBitmapContextGetData(ctx));
            const size_t stride = CGBitmapContextGetBytesPerRow(ctx);
            out_rgba->resize(pw * ph * 4);
            for (size_t y = 0; y < ph; ++y) std::memcpy(out_rgba->data() + y * pw * 4, src + y * stride, pw * 4);
        }
        if (png_path.empty()) {
            CGContextRelease(ctx);
            return out_rgba != nullptr;
        }
        CGImageRef img = CGBitmapContextCreateImage(ctx);
        CGContextRelease(ctx);
        if (!img) return false;
        NSBitmapImageRep* rep = [[NSBitmapImageRep alloc] initWithCGImage:img];
        CGImageRelease(img);
        NSData* png = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        NSString* out = [NSString stringWithUTF8String:png_path.c_str()];
        return out && [png writeToFile:out atomically:YES];
    }
}

} // namespace mac_native
} // namespace looping

namespace looping {
namespace mac_native {

int run_mac_native_window(const DirectXWindowSpec& spec, int max_frames, bool show_window) {
    const bool has_drawnative = spec.custom_ui_mode || !spec.draw_ops.empty();
    const bool has_game_stage = !has_drawnative && (
        spec.is_3d_mode ||
        !spec.entities_2d.empty() ||
        !spec.entities_3d.empty() ||
        !spec.stage_presets.empty() ||
        spec.algebra_table.enabled
    );

    StageSimState sim;
    int canvas_w = std::max(320, static_cast<int>(spec.width) - (has_game_stage ? 340 : 0));
    int canvas_h = std::max(240, static_cast<int>(spec.height) - (has_game_stage ? 140 : 0));
    sim.init(spec, canvas_w, canvas_h);

    if (!show_window) {
        int frames = max_frames > 0 ? max_frames : 3;
        for (int i = 0; i < frames; ++i) {
            sim.step(1.0 / 60.0);
        }
        return (sim.frame_count == frames && sim.last_frame_hash != 0) ? 0 : 1;
    }

    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];

        // ── MODE A: DrawNative / NativWindow freeform UI (zero template chrome) ──
        if (has_drawnative) {
            LoopingDrawNativeView* dnView = nil;
            NSWindow* dnWin = nw_make_window(sim.spec, &dnView);
            static LoopingMacWindowController* s_dn_ctrl = nil;
            s_dn_ctrl = [[LoopingMacWindowController alloc] init];
            s_dn_ctrl.window = dnWin;
            s_dn_ctrl.sim = &sim;
            [dnWin setDelegate:s_dn_ctrl];
            for (const auto& tn : spec.tones) play_pcm_tone_macos(tn.freq_hz, tn.duration_ms);
            [dnWin makeKeyAndOrderFront:nil];
            [NSApp activateIgnoringOtherApps:YES];
            [NSApp run];
            return 0;
        }

        CGFloat winW = std::max(720.0, spec.width);
        CGFloat winH = std::max(480.0, spec.height);
        NSRect frame = NSMakeRect(0, 0, winW, winH);
        NSWindowStyleMask style = NSWindowStyleMaskTitled |
                                  NSWindowStyleMaskClosable |
                                  NSWindowStyleMaskMiniaturizable |
                                  NSWindowStyleMaskResizable;

        NSWindow* win = [[NSWindow alloc] initWithContentRect:frame
                                                    styleMask:style
                                                      backing:NSBackingStoreBuffered
                                                        defer:NO];
        NSString* titleStr = [NSString stringWithUTF8String:spec.title.c_str()] ?: @"Looping Native Window";
        [win setTitle:titleStr];
        [win setAcceptsMouseMovedEvents:YES];
        [win center];

        LoopingMacWindowController* ctrl = [[LoopingMacWindowController alloc] init];
        ctrl.window = win;
        ctrl.sim = &sim;
        ctrl.maxFrames = max_frames;
        ctrl.buttonActions = [NSMutableArray array];
        ctrl.buttonSnippets = [NSMutableArray array];
        ctrl.cardBodyLabels = [NSMutableArray array];
        ctrl.sliderViews = [NSMutableArray array];
        ctrl.toggleViews = [NSMutableArray array];
        [win setDelegate:ctrl];

        NSView* root = [win contentView];
        [root setWantsLayer:YES];
        root.layer.backgroundColor = nscolor_from_hex(spec.bg_color, 1.0).CGColor;

        // Header bar
        CGFloat headerH = 44.0;
        NSView* header = [[NSView alloc] initWithFrame:NSMakeRect(0, winH - headerH, winW, headerH)];
        header.autoresizingMask = NSViewWidthSizable | NSViewMinYMargin;
        [header setWantsLayer:YES];
        header.layer.backgroundColor = nscolor_from_hex(spec.card_bg, 0.95).CGColor;
        [root addSubview:header];

        NSString* hdrStr = [NSString stringWithUTF8String:
            (spec.header_text.empty() ? spec.title : spec.header_text).c_str()] ?: titleStr;
        NSTextField* titleLbl = [NSTextField labelWithString:hdrStr];
        titleLbl.frame = NSMakeRect(16, 10, winW * 0.62, 24);
        titleLbl.font = [NSFont systemFontOfSize:13 weight:NSFontWeightBold];
        titleLbl.textColor = [NSColor whiteColor];
        [header addSubview:titleLbl];

        NSString* badgeStr = [NSString stringWithUTF8String:
            (spec.badge_label.empty() ? "AppKit + ASM • Zero Python" : spec.badge_label).c_str()];
        NSTextField* badgeLbl = [NSTextField labelWithString:badgeStr];
        badgeLbl.frame = NSMakeRect(winW - 310, 12, 294, 20);
        badgeLbl.alignment = NSTextAlignmentRight;
        badgeLbl.font = [NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightSemibold];
        badgeLbl.textColor = nscolor_from_hex(spec.accent_color, 1.0);
        badgeLbl.autoresizingMask = NSViewMinXMargin;
        [header addSubview:badgeLbl];

        // ── MODE B: Pure App UI Mode (Honors Exact Card/Button Coordinates, No Game Stage!) ──
        if (!has_game_stage) {
            CGFloat statusH = 30.0;
            CGFloat contentH = winH - headerH - statusH;
            NSScrollView* appScroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(0, statusH, winW, contentH)];
            appScroll.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            appScroll.hasVerticalScroller = YES;
            appScroll.drawsBackground = NO;
            [root addSubview:appScroll];

            bool has_coords = false;
            double maxCoordX = winW, maxCoordY = contentH;
            for (const auto& c : spec.cards) {
                if (c.x > 0 || c.y > 0) has_coords = true;
                maxCoordX = std::max(maxCoordX, c.x + std::max(120.0, c.width) + 20.0);
                maxCoordY = std::max(maxCoordY, c.y + std::max(60.0, c.height) + 20.0);
            }
            for (const auto& b : spec.buttons) {
                if (b.x > 0 || b.y > 0) has_coords = true;
                maxCoordX = std::max(maxCoordX, b.x + std::max(100.0, b.width) + 20.0);
                maxCoordY = std::max(maxCoordY, b.y + std::max(32.0, b.height) + 20.0);
            }

            CGFloat scaleX = (has_coords && maxCoordX > winW) ? (winW / maxCoordX) : 1.0;
            LoopingMacFlippedView* canvasDoc = [[LoopingMacFlippedView alloc]
                initWithFrame:NSMakeRect(0, 0, winW, std::max(contentH, static_cast<CGFloat>(maxCoordY)))];

            CGFloat flowY = 18.0;
            for (const auto& lblTxt : spec.labels) {
                NSString* sTxt = [NSString stringWithUTF8String:unescape_display_text(lblTxt).c_str()] ?: @"";
                NSTextField* lbl = [NSTextField wrappingLabelWithString:sTxt];
                lbl.frame = NSMakeRect(20, flowY, winW - 40, 22);
                lbl.font = [NSFont systemFontOfSize:13 weight:NSFontWeightSemibold];
                lbl.textColor = nscolor_from_hex(spec.accent_color, 1.0);
                [canvasDoc addSubview:lbl];
                flowY += 26.0;
            }

            // Render every card cleanly at its real (x, y, w, h) in a FLIPPED box (Title on TOP!)
            for (size_t i = 0; i < spec.cards.size(); ++i) {
                const auto& card = spec.cards[i];
                CGFloat cx = has_coords ? card.x * scaleX : 20.0;
                CGFloat cy = has_coords ? card.y : flowY;
                CGFloat cw = has_coords ? std::max(140.0, card.width * scaleX) : (winW - 40.0);
                CGFloat ch = has_coords ? std::max(64.0, card.height) : 96.0;

                LoopingMacFlippedView* box = [[LoopingMacFlippedView alloc] initWithFrame:NSMakeRect(cx, cy, cw, ch)];
                [box setWantsLayer:YES];
                box.layer.backgroundColor = nscolor_from_hex(spec.card_bg, 0.94).CGColor;
                box.layer.cornerRadius = 12.0;
                box.layer.borderWidth = 1.0;
                box.layer.borderColor = nscolor_from_hex(spec.card_border, 1.0).CGColor;

                NSString* cTitle = [NSString stringWithUTF8String:unescape_display_text(card.title).c_str()] ?: @"Card";
                NSTextField* cLbl = [NSTextField labelWithString:cTitle];
                cLbl.frame = NSMakeRect(14, 10, cw - 28, 20);
                cLbl.font = [NSFont systemFontOfSize:13 weight:NSFontWeightBold];
                cLbl.textColor = nscolor_from_hex(spec.primary_color, 1.0);
                [box addSubview:cLbl];

                NSString* cText = [NSString stringWithUTF8String:unescape_display_text(card.text).c_str()] ?: @"";
                NSTextField* cBody = [NSTextField wrappingLabelWithString:cText];
                cBody.frame = NSMakeRect(14, 34, cw - 28, std::max(22.0, ch - 44.0));
                cBody.font = [NSFont systemFontOfSize:11.5];
                cBody.textColor = [NSColor colorWithWhite:0.88 alpha:1.0];
                [box addSubview:cBody];
                [ctrl.cardBodyLabels addObject:cBody];
                [canvasDoc addSubview:box];
                if (!has_coords) flowY += ch + 12.0;
            }

            // Render inputs, sliders, toggles, progress bars
            for (const auto& inp : spec.inputs) {
                CGFloat ix = (inp.x > 0) ? inp.x * scaleX : 20.0;
                CGFloat iy = (inp.y > 0) ? inp.y : flowY;
                CGFloat iw = std::max(140.0, inp.width * scaleX);
                NSTextField* tf = [[NSTextField alloc] initWithFrame:NSMakeRect(ix, iy, iw, 28)];
                tf.placeholderString = [NSString stringWithUTF8String:inp.placeholder.c_str()] ?: @"";
                tf.stringValue = [NSString stringWithUTF8String:inp.value.c_str()] ?: @"";
                [canvasDoc addSubview:tf];
                if (inp.y <= 0) flowY += 36.0;
            }

            if (!spec.sliders.empty() || !spec.toggles.empty() || !spec.progress_bars.empty()) {
                CGFloat ctrlY = std::max(flowY, static_cast<CGFloat>(maxCoordY));
                for (size_t i = 0; i < spec.sliders.size(); ++i) {
                    const auto& sl = spec.sliders[i];
                    NSTextField* lbl = [NSTextField labelWithString:[NSString stringWithUTF8String:sl.label.c_str()] ?: @"Slider"];
                    lbl.frame = NSMakeRect(20, ctrlY, winW - 40, 18);
                    lbl.font = [NSFont systemFontOfSize:12 weight:NSFontWeightSemibold];
                    lbl.textColor = [NSColor colorWithWhite:0.86 alpha:1.0];
                    [canvasDoc addSubview:lbl];
                    NSSlider* sld = [NSSlider sliderWithValue:sl.current_val minValue:sl.min_val maxValue:sl.max_val
                                                       target:ctrl action:@selector(onSliderChanged:)];
                    sld.frame = NSMakeRect(20, ctrlY + 20, std::min<CGFloat>(360.0, winW - 40), 22);
                    sld.tag = static_cast<NSInteger>(i);
                    [ctrl.sliderViews addObject:sld];
                    [canvasDoc addSubview:sld];
                    ctrlY += 48.0;
                }
                for (size_t i = 0; i < spec.toggles.size(); ++i) {
                    const auto& tg = spec.toggles[i];
                    NSButton* chk = [NSButton checkboxWithTitle:[NSString stringWithUTF8String:tg.label.c_str()] ?: @"Toggle"
                                                         target:ctrl action:@selector(onToggleChanged:)];
                    chk.frame = NSMakeRect(20, ctrlY, winW - 40, 24);
                    chk.state = tg.is_checked ? NSControlStateValueOn : NSControlStateValueOff;
                    chk.tag = static_cast<NSInteger>(i);
                    [ctrl.toggleViews addObject:chk];
                    [canvasDoc addSubview:chk];
                    ctrlY += 30.0;
                }
                for (const auto& pr : spec.progress_bars) {
                    NSTextField* lbl = [NSTextField labelWithString:[NSString stringWithUTF8String:pr.label.c_str()] ?: @"Progress"];
                    lbl.frame = NSMakeRect(20, ctrlY, winW - 40, 18);
                    lbl.font = [NSFont systemFontOfSize:11.5];
                    lbl.textColor = [NSColor colorWithWhite:0.84 alpha:1.0];
                    [canvasDoc addSubview:lbl];
                    NSProgressIndicator* bar = [[NSProgressIndicator alloc] initWithFrame:NSMakeRect(20, ctrlY + 20, std::min<CGFloat>(360.0, winW - 40), 12)];
                    bar.indeterminate = NO; bar.minValue = 0.0; bar.maxValue = 1.0;
                    double maxV = pr.max_val > 0.0 ? pr.max_val : 100.0;
                    bar.doubleValue = std::max(0.0, std::min(1.0, (pr.progress > 1.0 || maxV > 1.0) ? (pr.progress / maxV) : pr.progress));
                    [canvasDoc addSubview:bar];
                    ctrlY += 38.0;
                }
                maxCoordY = std::max(maxCoordY, static_cast<double>(ctrlY + 12.0));
            }

            for (size_t i = 0; i < spec.buttons.size(); ++i) {
                const auto& btn = spec.buttons[i];
                CGFloat bx = has_coords ? btn.x * scaleX : 20.0;
                CGFloat by = has_coords ? btn.y : flowY;
                CGFloat bw = std::max(110.0, btn.width * scaleX);
                CGFloat bh = std::max(28.0, std::min(40.0, btn.height));
                NSString* bTitle = [NSString stringWithUTF8String:btn.text.c_str()] ?: @"Action";
                NSButton* nsBtn = [NSButton buttonWithTitle:bTitle target:ctrl action:@selector(onDynamicButtonClicked:)];
                nsBtn.frame = NSMakeRect(bx, by, bw, bh);
                nsBtn.bezelStyle = NSBezelStyleRounded;
                nsBtn.tag = static_cast<NSInteger>(i);
                [ctrl.buttonActions addObject:[NSString stringWithUTF8String:btn.action.c_str()] ?: @""];
                [ctrl.buttonSnippets addObject:[NSString stringWithUTF8String:btn.snippet.c_str()] ?: @""];
                [canvasDoc addSubview:nsBtn];
                if (!has_coords) flowY += bh + 10.0;
            }

            canvasDoc.frame = NSMakeRect(0, 0, winW, std::max(contentH, std::max(flowY + 20.0, static_cast<CGFloat>(maxCoordY))));
            [appScroll setDocumentView:canvasDoc];

            // Sleek single-line bottom status strip (instead of bulky terminal drawer)
            NSScrollView* logScroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(0, 0, winW, statusH)];
            logScroll.autoresizingMask = NSViewWidthSizable | NSViewMaxYMargin;
            NSTextView* logTV = [[NSTextView alloc] initWithFrame:logScroll.bounds];
            logTV.editable = NO;
            logTV.backgroundColor = nscolor_from_hex(spec.log_bg, 0.96);
            logTV.textColor = nscolor_from_hex(spec.accent_color, 0.92);
            logTV.font = [NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular];
            logScroll.documentView = logTV;
            [root addSubview:logScroll];
            ctrl.logTextView = logTV;
            [ctrl appendLog:[NSString stringWithFormat:@"%s • Native App Layout", spec.title.c_str()]];

            for (const auto& tn : spec.tones) play_pcm_tone_macos(tn.freq_hz, tn.duration_ms);
            [win makeKeyAndOrderFront:nil];
            [NSApp activateIgnoringOtherApps:YES];
            static LoopingMacWindowController* s_app_ctrl = nil;
            s_app_ctrl = ctrl;
            (void)s_app_ctrl;
            [NSApp run];
            return 0;
        }

        // ── MODE C: Game Stage Mode (2D / 3D Entities & Presets) ──
        // Left Stage Canvas (for 2D/3D entities or telemetry)
        CGFloat sidebarW = 320.0;
        CGFloat logH = 92.0;
        CGFloat bodyH = winH - headerH - logH - 24.0;
        CGFloat stageW = std::max(260.0, winW - sidebarW - 36.0);

        LoopingMacCanvasView* canvas = [[LoopingMacCanvasView alloc]
            initWithFrame:NSMakeRect(14, logH + 14, stageW, bodyH)];
        canvas.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        canvas.sim = &sim;
        [canvas setWantsLayer:YES];
        canvas.layer.cornerRadius = 10.0;
        canvas.layer.borderWidth = 1.0;
        canvas.layer.borderColor = nscolor_from_hex(spec.card_border, 1.0).CGColor;
        [root addSubview:canvas];
        ctrl.canvasView = canvas;

        // Right Scrollable Controls, Presets, Cards & Algebra Table Sidebar
        NSScrollView* sideScroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(stageW + 24, logH + 14, sidebarW, bodyH)];
        sideScroll.autoresizingMask = NSViewMinXMargin | NSViewHeightSizable;
        sideScroll.hasVerticalScroller = YES;
        sideScroll.drawsBackground = NO;
        [root addSubview:sideScroll];

        LoopingMacFlippedView* sidebar = [[LoopingMacFlippedView alloc] initWithFrame:NSMakeRect(0, 0, sidebarW - 14, bodyH)];
        CGFloat curY = 6.0;
        CGFloat innerW = sidebarW - 18.0;

        for (const auto& lblTxt : spec.labels) {
            NSString* sTxt = [NSString stringWithUTF8String:lblTxt.c_str()] ?: @"";
            NSTextField* lbl = [NSTextField wrappingLabelWithString:sTxt];
            lbl.frame = NSMakeRect(0, curY, innerW, 20);
            lbl.font = [NSFont systemFontOfSize:11 weight:NSFontWeightSemibold];
            lbl.textColor = nscolor_from_hex(spec.accent_color, 1.0);
            [sidebar addSubview:lbl];
            curY += 22.0;
        }

        if (!spec.stage_presets.empty()) {
            NSTextField* pHdr = [NSTextField labelWithString:@"STAGE PRESETS"];
            pHdr.frame = NSMakeRect(0, curY, innerW, 16);
            pHdr.font = [NSFont monospacedSystemFontOfSize:10 weight:NSFontWeightBold];
            pHdr.textColor = [NSColor colorWithWhite:0.75 alpha:1.0];
            [sidebar addSubview:pHdr];
            curY += 18.0;
            for (size_t pi = 0; pi < spec.stage_presets.size(); ++pi) {
                const auto& pr = spec.stage_presets[pi];
                NSString* pTitle = [NSString stringWithUTF8String:pr.label.c_str()] ?: @"Stage";
                NSButton* pBtn = [NSButton buttonWithTitle:pTitle target:ctrl action:@selector(onPresetClicked:)];
                pBtn.frame = NSMakeRect(0, curY, innerW, 24);
                pBtn.bezelStyle = NSBezelStyleRounded;
                pBtn.font = [NSFont systemFontOfSize:11];
                pBtn.tag = static_cast<NSInteger>(pi);
                [sidebar addSubview:pBtn];
                curY += 26.0;
            }
            curY += 4.0;
        }

        for (const auto& card : spec.cards) {
            CGFloat ch = 72.0;
            LoopingMacFlippedView* box = [[LoopingMacFlippedView alloc] initWithFrame:NSMakeRect(0, curY, innerW, ch)];
            [box setWantsLayer:YES];
            box.layer.backgroundColor = nscolor_from_hex(spec.card_bg, 0.92).CGColor;
            box.layer.cornerRadius = 8.0;
            box.layer.borderWidth = 1.0;
            box.layer.borderColor = nscolor_from_hex(spec.card_border, 1.0).CGColor;

            NSString* cTitle = [NSString stringWithUTF8String:unescape_display_text(card.title).c_str()] ?: @"Card";
            NSTextField* cLbl = [NSTextField labelWithString:cTitle];
            cLbl.frame = NSMakeRect(10, 6, innerW - 20, 18);
            cLbl.font = [NSFont systemFontOfSize:12 weight:NSFontWeightBold];
            cLbl.textColor = nscolor_from_hex(spec.primary_color, 1.0);
            [box addSubview:cLbl];

            NSString* cText = [NSString stringWithUTF8String:unescape_display_text(card.text).c_str()] ?: @"";
            NSTextField* cBody = [NSTextField wrappingLabelWithString:cText];
            cBody.frame = NSMakeRect(10, 26, innerW - 20, ch - 32);
            cBody.font = [NSFont systemFontOfSize:11];
            cBody.textColor = [NSColor colorWithWhite:0.86 alpha:1.0];
            [box addSubview:cBody];
            [ctrl.cardBodyLabels addObject:cBody];
            [sidebar addSubview:box];
            curY += ch + 8.0;
        }

        for (const auto& inp : spec.inputs) {
            NSTextField* tf = [[NSTextField alloc] initWithFrame:NSMakeRect(0, curY, innerW, 26)];
            tf.placeholderString = [NSString stringWithUTF8String:inp.placeholder.c_str()] ?: @"";
            tf.stringValue = [NSString stringWithUTF8String:inp.value.c_str()] ?: @"";
            [sidebar addSubview:tf];
            curY += 32.0;
        }

        for (size_t i = 0; i < spec.sliders.size(); ++i) {
            const auto& sl = spec.sliders[i];
            NSTextField* lbl = [NSTextField labelWithString:
                [NSString stringWithUTF8String:sl.label.c_str()] ?: @"Slider"];
            lbl.frame = NSMakeRect(0, curY, innerW, 16);
            lbl.font = [NSFont systemFontOfSize:11];
            lbl.textColor = [NSColor colorWithWhite:0.82 alpha:1.0];
            [sidebar addSubview:lbl];

            NSSlider* slider = [NSSlider sliderWithValue:sl.current_val
                                                minValue:sl.min_val
                                                maxValue:sl.max_val
                                                  target:ctrl
                                                  action:@selector(onSliderChanged:)];
            slider.frame = NSMakeRect(0, curY + 16, innerW, 20);
            slider.tag = static_cast<NSInteger>(i);
            [ctrl.sliderViews addObject:slider];
            [sidebar addSubview:slider];
            curY += 40.0;
        }

        for (size_t i = 0; i < spec.toggles.size(); ++i) {
            const auto& tg = spec.toggles[i];
            NSString* tTitle = [NSString stringWithUTF8String:tg.label.c_str()] ?: @"Toggle";
            NSButton* chk = [NSButton checkboxWithTitle:tTitle target:ctrl action:@selector(onToggleChanged:)];
            chk.frame = NSMakeRect(0, curY, innerW, 22);
            chk.state = tg.is_checked ? NSControlStateValueOn : NSControlStateValueOff;
            chk.tag = static_cast<NSInteger>(i);
            [ctrl.toggleViews addObject:chk];
            [sidebar addSubview:chk];
            curY += 26.0;
        }

        for (const auto& pr : spec.progress_bars) {
            NSTextField* lbl = [NSTextField labelWithString:
                [NSString stringWithUTF8String:pr.label.c_str()] ?: @"Progress"];
            lbl.frame = NSMakeRect(0, curY, innerW, 16);
            lbl.font = [NSFont systemFontOfSize:11];
            lbl.textColor = [NSColor colorWithWhite:0.82 alpha:1.0];
            [sidebar addSubview:lbl];

            NSProgressIndicator* bar = [[NSProgressIndicator alloc] initWithFrame:NSMakeRect(0, curY + 16, innerW, 12)];
            bar.indeterminate = NO;
            bar.minValue = 0.0;
            bar.maxValue = 1.0;
            double maxV = pr.max_val > 0.0 ? pr.max_val : 100.0;
            double normProgress = (pr.progress > 1.0 || maxV > 1.0) ? (pr.progress / maxV) : pr.progress;
            bar.doubleValue = std::max(0.0, std::min(1.0, normProgress));
            [sidebar addSubview:bar];
            curY += 32.0;
        }

        for (size_t i = 0; i < spec.buttons.size(); ++i) {
            const auto& btn = spec.buttons[i];
            NSString* bTitle = [NSString stringWithUTF8String:btn.text.c_str()] ?: @"Action";
            NSButton* nsBtn = [NSButton buttonWithTitle:bTitle target:ctrl action:@selector(onDynamicButtonClicked:)];
            nsBtn.frame = NSMakeRect(0, curY, innerW, 28);
            nsBtn.bezelStyle = NSBezelStyleRounded;
            nsBtn.tag = static_cast<NSInteger>(i);
            [ctrl.buttonActions addObject:[NSString stringWithUTF8String:btn.action.c_str()] ?: @""];
            [ctrl.buttonSnippets addObject:[NSString stringWithUTF8String:btn.snippet.c_str()] ?: @""];
            [sidebar addSubview:nsBtn];
            curY += 32.0;
        }

        if (spec.algebra_table.enabled) {
            curY += 4.0;
            NSString* tblHdr = [NSString stringWithUTF8String:spec.algebra_table.title.c_str()] ?: @"Physics Table";
            NSTextField* tLbl = [NSTextField labelWithString:tblHdr];
            tLbl.frame = NSMakeRect(0, curY, innerW, 18);
            tLbl.font = [NSFont systemFontOfSize:11 weight:NSFontWeightBold];
            tLbl.textColor = nscolor_from_hex(spec.primary_color, 1.0);
            [sidebar addSubview:tLbl];
            curY += 20.0;

            for (const auto& r : spec.algebra_table.rows) {
                double em = 0.5 * r.m * r.v * r.v + 9.8 * r.m * r.h;
                bool peak = r.hits >= spec.algebra_table.threshold;
                NSString* rStr = [NSString stringWithFormat:@"%@ | Em=%.0fJ | Hits=%.0f%s",
                                  [NSString stringWithUTF8String:r.label.c_str()] ?: @"",
                                  em, r.hits, peak ? " [MAX]" : ""];
                NSTextField* rLbl = [NSTextField wrappingLabelWithString:rStr];
                rLbl.frame = NSMakeRect(0, curY, innerW, 28);
                rLbl.font = [NSFont monospacedSystemFontOfSize:10 weight:(peak ? NSFontWeightBold : NSFontWeightRegular)];
                rLbl.textColor = peak ? nscolor_from_hex(spec.accent_color, 1.0) : [NSColor colorWithWhite:0.78 alpha:1.0];
                [sidebar addSubview:rLbl];
                curY += 30.0;
            }
        }

        sidebar.frame = NSMakeRect(0, 0, sidebarW - 14, std::max(bodyH, curY + 8.0));
        [sideScroll setDocumentView:sidebar];

        // Bottom Telemetry Log Drawer
        NSScrollView* logScroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(14, 10, winW - 28, logH - 6)];
        logScroll.autoresizingMask = NSViewWidthSizable | NSViewMaxYMargin;
        logScroll.hasVerticalScroller = YES;
        NSTextView* logTV = [[NSTextView alloc] initWithFrame:logScroll.bounds];
        logTV.editable = NO;
        logTV.backgroundColor = nscolor_from_hex(spec.log_bg, 1.0);
        logTV.textColor = nscolor_from_hex(spec.log_fg, 1.0);
        logTV.font = [NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular];
        logScroll.documentView = logTV;
        [root addSubview:logScroll];
        ctrl.logTextView = logTV;

        for (const auto& l : sim.logs) {
            [ctrl appendLog:[NSString stringWithUTF8String:l.c_str()] ?: @""];
        }
        for (const auto& tn : spec.tones) {
            play_pcm_tone_macos(tn.freq_hz, tn.duration_ms);
        }

        double interval = 1.0 / std::max(30, std::min(120, spec.target_fps));
        ctrl.renderTimer = [NSTimer scheduledTimerWithTimeInterval:interval
                                                            target:ctrl
                                                          selector:@selector(onTick:)
                                                          userInfo:nil
                                                           repeats:YES];
        [win makeKeyAndOrderFront:nil];
        [win makeFirstResponder:canvas];
        [NSApp activateIgnoringOtherApps:YES];
        static LoopingMacWindowController* s_active_ctrl = nil;
        s_active_ctrl = ctrl;
        (void)s_active_ctrl;
        [NSApp run];
    }
    return 0;
}

} // namespace mac_native
} // namespace looping

// =============================================================================
// NativBuffer macOS Cocoa BGRA32 Scanout Presenter
// Presentador nativo Cocoa BGRA32 para NativBuffer en macOS
// =============================================================================
@interface NativBufferCocoaView : NSView
@property (nonatomic, assign) looping::nativbuffer::NativFramebuffer* fb;
@property (nonatomic, assign) const looping::DirectXWindowSpec* spec;
@property (nonatomic, assign) looping::nativbuffer::NativRuntimeState* state;
@property (nonatomic, assign) const looping::nativbuffer::BundledLoopUI* loopui;
@end

@implementation NativBufferCocoaView

- (BOOL)acceptsFirstResponder { return YES; }

- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    for (NSTrackingArea* area in self.trackingAreas) {
        [self removeTrackingArea:area];
    }
    NSTrackingAreaOptions opts = NSTrackingMouseMoved | NSTrackingActiveInKeyWindow | NSTrackingInVisibleRect;
    NSTrackingArea* track = [[NSTrackingArea alloc] initWithRect:self.bounds options:opts owner:self userInfo:nil];
    [self addTrackingArea:track];
}

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];
    if (!_fb || !_spec || !_state) return;
    int bw = std::max(320, static_cast<int>(self.bounds.size.width));
    int bh = std::max(240, static_cast<int>(self.bounds.size.height));
    if (_fb->width != bw || _fb->height != bh) _fb->resize(bw, bh);
    looping::nativbuffer::render_spec_frame(*_fb, *_spec, *_state, _loopui);

    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
    CGDataProviderRef provider = CGDataProviderCreateWithData(
        nullptr,
        _fb->pixels.data(),
        _fb->pixels.size() * sizeof(uint32_t),
        nullptr
    );
    CGImageRef img = CGImageCreate(
        static_cast<size_t>(_fb->width),
        static_cast<size_t>(_fb->height),
        8, 32,
        static_cast<size_t>(_fb->width) * 4,
        cs,
        kCGBitmapByteOrder32Little | kCGImageAlphaNoneSkipFirst,
        provider,
        nullptr,
        false,
        kCGRenderingIntentDefault
    );
    if (img) {
        CGContextDrawImage(ctx, self.bounds, img);
        CGImageRelease(img);
    }
    CGDataProviderRelease(provider);
    CGColorSpaceRelease(cs);
}

- (NSPoint)toTopLeft:(NSEvent*)event {
    NSPoint p = [self convertPoint:[event locationInWindow] fromView:nil];
    return NSMakePoint(p.x, self.bounds.size.height - p.y);
}

- (void)mouseMoved:(NSEvent*)event {
    if (!_state) return;
    NSPoint p = [self toTopLeft:event];
    _state->mouse_x = static_cast<int>(p.x);
    _state->mouse_y = static_cast<int>(p.y);
    [self setNeedsDisplay:YES];
}

- (void)mouseDown:(NSEvent*)event {
    if (!_fb || !_state) return;
    [[self window] makeFirstResponder:self];
    NSPoint p = [self toTopLeft:event];
    _state->mouse_x = static_cast<int>(p.x);
    _state->mouse_y = static_cast<int>(p.y);
    looping::nativbuffer::handle_click(*_fb, *_state, _spec);
    [self setNeedsDisplay:YES];
}

- (void)setKey:(NSEvent*)event down:(BOOL)down {
    if (!_state) return;
    unsigned short kc = [event keyCode];
    NSString* ch = [[event charactersIgnoringModifiers] lowercaseString];
    if (kc == 53 || ([ch isEqualToString:@"q"] && down)) {
        if (down) _state->quit_requested = true;
    } else if (kc == 123 || [ch isEqualToString:@"a"]) {
        _state->key_left = down;
    } else if (kc == 124 || [ch isEqualToString:@"d"]) {
        _state->key_right = down;
    } else if (kc == 126 || [ch isEqualToString:@"w"]) {
        _state->key_up = down;
    } else if (kc == 125 || [ch isEqualToString:@"s"]) {
        _state->key_down = down;
    } else if (kc == 49) {
        _state->key_jump = down;
    } else if (kc == 36 || [ch isEqualToString:@"z"] || [ch isEqualToString:@"j"] || [ch isEqualToString:@"f"]) {
        _state->key_action = down;
    } else if ([ch isEqualToString:@"r"]) {
        if (down) _state->restart_requested = true;
    }
}

- (void)keyDown:(NSEvent*)event { [self setKey:event down:YES]; }
- (void)keyUp:(NSEvent*)event   { [self setKey:event down:NO]; }

@end

@interface NativBufferCocoaController : NSObject <NSWindowDelegate>
@property (nonatomic, strong) NSWindow* window;
@property (nonatomic, strong) NativBufferCocoaView* canvas;
@property (nonatomic, strong) NSTimer* timer;
@property (nonatomic, assign) const looping::DirectXWindowSpec* spec;
@property (nonatomic, assign) looping::nativbuffer::NativRuntimeState* state;
@property (nonatomic, assign) int maxFrames;
@property (nonatomic, assign) int renderedFrames;
@end

@implementation NativBufferCocoaController

- (void)onTick:(NSTimer*)t {
    (void)t;
    if (!_spec || !_state) return;
    looping::nativbuffer::step_runtime_state(*_spec, *_state, 1.0 / 60.0);
    self.renderedFrames += 1;
    if (_state->quit_requested || (self.maxFrames > 0 && self.renderedFrames >= self.maxFrames)) {
        [self.timer invalidate];
        [NSApp stop:nil];
        [self.window close];
        return;
    }
    [self.canvas setNeedsDisplay:YES];
}

- (void)windowWillClose:(NSNotification*)notification {
    (void)notification;
    if (_state) _state->quit_requested = true;
    [self.timer invalidate];
    [NSApp stop:nil];
}

@end

namespace looping {
namespace mac_native {

int run_mac_nativbuffer_window(const DirectXWindowSpec& spec,
                               const void* bundled_ui_ptr,
                               const void* virtual_files_ptr,
                               int max_frames,
                               uint64_t* out_digest) {
    const auto* lui = static_cast<const looping::nativbuffer::BundledLoopUI*>(bundled_ui_ptr);
    const auto* vfiles = static_cast<const std::map<std::string, std::string>*>(virtual_files_ptr);

    looping::nativbuffer::NativFramebuffer fb;
    if (vfiles) fb.virtual_files = *vfiles;
    int init_w = std::max(640, static_cast<int>(spec.width));
    int init_h = std::max(360, static_cast<int>(spec.height));
    fb.resize(init_w, init_h);

    looping::nativbuffer::NativRuntimeState st;
    st.draw_software_cursor = false;

    @autoreleasepool {
        NSApplication* app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];

        NSRect frame = NSMakeRect(0, 0, init_w, init_h);
        NSWindowStyleMask style = NSWindowStyleMaskTitled |
                                  NSWindowStyleMaskClosable |
                                  NSWindowStyleMaskMiniaturizable |
                                  NSWindowStyleMaskResizable;
        NSWindow* win = [[NSWindow alloc] initWithContentRect:frame
                                                    styleMask:style
                                                      backing:NSBackingStoreBuffered
                                                        defer:NO];
        std::string title = (spec.title.empty() ? "Looping App" : spec.title) + " — NativBuffer";
        [win setTitle:[NSString stringWithUTF8String:title.c_str()] ?: @"NativBuffer"];
        [win setMinSize:NSMakeSize(480, 320)];
        [win setAcceptsMouseMovedEvents:YES];
        [win center];

        NativBufferCocoaView* canvas = [[NativBufferCocoaView alloc] initWithFrame:frame];
        canvas.fb = &fb;
        canvas.spec = &spec;
        canvas.state = &st;
        canvas.loopui = lui;
        canvas.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        [win setContentView:canvas];
        [win makeFirstResponder:canvas];

        NativBufferCocoaController* ctrl = [[NativBufferCocoaController alloc] init];
        ctrl.window = win;
        ctrl.canvas = canvas;
        ctrl.spec = &spec;
        ctrl.state = &st;
        ctrl.maxFrames = max_frames;
        ctrl.renderedFrames = 0;
        [win setDelegate:ctrl];

        ctrl.timer = [NSTimer scheduledTimerWithTimeInterval:(1.0 / 60.0)
                                                      target:ctrl
                                                    selector:@selector(onTick:)
                                                    userInfo:nil
                                                     repeats:YES];
        [win makeKeyAndOrderFront:nil];
        [app activateIgnoringOtherApps:YES];
        [app run];
    }

    if (out_digest) *out_digest = fb.fnv1a64();
    return 0;
}

} // namespace mac_native
} // namespace looping

#endif
