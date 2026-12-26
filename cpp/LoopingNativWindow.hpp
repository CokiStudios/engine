#pragma once

// =============================================================================
// NativWindow — window identity, vector paths, paints and live events
// [EN] Portable half of the NativWindow API: everything here is plain C++17 with
//      no OS calls, so parsing and state can be tested on any platform. The macOS
//      renderer and event loop live in LoopingMacWindow.mm.
// [ES] Mitad portable de la API NativWindow: C++17 puro, sin llamadas al sistema.
//      El render y el ciclo de eventos de macOS estan en LoopingMacWindow.mm.
// =============================================================================

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace looping {

struct NwRect {
    double x = 0, y = 0, w = 0, h = 0;
    bool contains(double px, double py) const {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

// Window identity. Defaults reproduce the classic titled window exactly.
struct NativWindowStyle {
    std::string chrome = "system";   // system | minimal | none
    std::string shape;               // "" | rounded | circle | path
    double shape_radius = 0;
    std::string shape_path;          // SVG path data, in window coordinates
    std::string material;            // "" | hud | popover | sidebar | menu | under | fullscreen
    std::string level = "normal";    // normal | floating | desktop
    std::string appearance;          // "" (follows the system) | light | dark
    std::string cursor;              // "" | hidden | crosshair | hand | text
    std::string place;               // "" | center | top-left | top-right | bottom-left | bottom-right | "x,y"
    bool transparent = false;
    bool shadow = true;
    bool resizable = true;
    bool escape_closes = true;
    double opacity = 1.0;
    double fps = 60.0;
    std::vector<NwRect> drag_regions; // a region with w <= 0 means the whole window

    bool is_custom() const {
        return chrome != "system" || !shape.empty() || !material.empty() || transparent;
    }
    // A shaped window cannot keep the system frame around it.
    bool is_borderless() const { return chrome == "none" || !shape.empty(); }
};

// ── Paints: "#rrggbb[aa]", "linear(angle,#a,#b@0.4,#c)" or "radial(#a,#b)" ──
struct NwPaint {
    enum Kind { Solid, Linear, Radial } kind = Solid;
    double angle = 90.0;             // degrees: 0 = left to right, 90 = top to bottom
    std::vector<std::pair<std::string, double>> stops;
};

inline std::string nw_trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

inline NwPaint nw_parse_paint(const std::string& raw) {
    NwPaint p;
    std::string s = nw_trim(raw);
    const bool lin = s.rfind("linear(", 0) == 0;
    const bool rad = s.rfind("radial(", 0) == 0;
    if ((!lin && !rad) || s.back() != ')') {
        p.stops.push_back({s, 0.0});
        return p;
    }
    p.kind = lin ? NwPaint::Linear : NwPaint::Radial;
    std::string body = s.substr(7, s.size() - 8);
    std::vector<std::string> parts;
    size_t start = 0;
    while (start <= body.size()) {
        size_t c = body.find(',', start);
        if (c == std::string::npos) c = body.size();
        std::string t = nw_trim(body.substr(start, c - start));
        if (!t.empty()) parts.push_back(t);
        start = c + 1;
    }
    std::vector<bool> placed;
    for (size_t i = 0; i < parts.size(); ++i) {
        const std::string& t = parts[i];
        if (i == 0 && lin && t[0] != '#') {
            p.angle = std::atof(t.c_str());
            continue;
        }
        size_t at = t.find('@');
        placed.push_back(at != std::string::npos);
        double pos = at == std::string::npos ? 0.0 : std::atof(t.c_str() + at + 1);
        p.stops.push_back({nw_trim(t.substr(0, at)), std::clamp(pos, 0.0, 1.0)});
    }
    if (p.stops.empty()) p.stops.push_back({"#00000000", 0.0});
    if (p.stops.size() == 1) p.kind = NwPaint::Solid;
    const size_t n = p.stops.size();
    for (size_t i = 0; i < n && n > 1; ++i) {
        if (!placed[i]) p.stops[i].second = static_cast<double>(i) / static_cast<double>(n - 1);
        if (i > 0) p.stops[i].second = std::max(p.stops[i].second, p.stops[i - 1].second);
    }
    return p;
}

// ── Color helpers ──
inline std::string nw_hex(double r, double g, double b, double a = 1.0) {
    auto u = [](double v) { return static_cast<int>(std::lround(std::clamp(v, 0.0, 1.0) * 255.0)); };
    char buf[16];
    if (a >= 0.9999) std::snprintf(buf, sizeof(buf), "#%02x%02x%02x", u(r), u(g), u(b));
    else std::snprintf(buf, sizeof(buf), "#%02x%02x%02x%02x", u(r), u(g), u(b), u(a));
    return buf;
}

// hue in degrees (wraps), saturation / lightness / alpha in 0..1
inline std::string nw_hsl(double h, double s, double l, double a = 1.0) {
    h = std::fmod(h, 360.0);
    if (h < 0) h += 360.0;
    s = std::clamp(s, 0.0, 1.0);
    l = std::clamp(l, 0.0, 1.0);
    const double c = (1.0 - std::abs(2.0 * l - 1.0)) * s;
    const double x = c * (1.0 - std::abs(std::fmod(h / 60.0, 2.0) - 1.0));
    const double m = l - c / 2.0;
    double r = 0, g = 0, b = 0;
    if (h < 60)       { r = c; g = x; }
    else if (h < 120) { r = x; g = c; }
    else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; }
    else if (h < 300) { r = x; b = c; }
    else              { r = c; b = x; }
    return nw_hex(r + m, g + m, b + m, a);
}

inline bool nw_parse_rgba(const std::string& hex, double out[4]) {
    std::string s = nw_trim(hex);
    if (!s.empty() && s[0] == '#') s.erase(0, 1);
    if (s.size() == 3) s = {s[0], s[0], s[1], s[1], s[2], s[2]};
    if (s.size() != 6 && s.size() != 8) return false;
    for (char c : s) if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
    out[3] = 1.0;
    for (size_t i = 0; i * 2 < s.size(); ++i) {
        out[i] = std::strtol(s.substr(i * 2, 2).c_str(), nullptr, 16) / 255.0;
    }
    return true;
}

inline std::string nw_mix(const std::string& c1, const std::string& c2, double t) {
    double a[4], b[4];
    if (!nw_parse_rgba(c1, a)) return c2;
    if (!nw_parse_rgba(c2, b)) return c1;
    t = std::clamp(t, 0.0, 1.0);
    return nw_hex(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t,
                  a[2] + (b[2] - a[2]) * t, a[3] + (b[3] - a[3]) * t);
}

// ── SVG path data -> absolute M / L / C / Z segments ──
struct NwPathSeg {
    char cmd = 'M';
    double v[6] = {0, 0, 0, 0, 0, 0};
};

inline void nw_arc_to_cubics(std::vector<NwPathSeg>& out, double x0, double y0, double rx, double ry,
                             double rot_deg, bool large, bool sweep, double x1, double y1) {
    const double pi = 3.14159265358979323846;
    rx = std::abs(rx);
    ry = std::abs(ry);
    if (rx < 1e-9 || ry < 1e-9) {
        NwPathSeg l; l.cmd = 'L'; l.v[0] = x1; l.v[1] = y1;
        out.push_back(l);
        return;
    }
    const double phi = rot_deg * pi / 180.0, cp = std::cos(phi), sp = std::sin(phi);
    const double dx = (x0 - x1) / 2.0, dy = (y0 - y1) / 2.0;
    const double xp = cp * dx + sp * dy, yp = -sp * dx + cp * dy;
    const double lam = (xp * xp) / (rx * rx) + (yp * yp) / (ry * ry);
    if (lam <= 1e-18) return; // same start and end point: SVG omits the arc
    if (lam > 1.0) { rx *= std::sqrt(lam); ry *= std::sqrt(lam); }
    const double num = rx * rx * ry * ry - rx * rx * yp * yp - ry * ry * xp * xp;
    const double den = rx * rx * yp * yp + ry * ry * xp * xp;
    double k = std::sqrt(std::max(0.0, num / den));
    if (large == sweep) k = -k;
    const double cxp = k * rx * yp / ry, cyp = -k * ry * xp / rx;
    const double cx = cp * cxp - sp * cyp + (x0 + x1) / 2.0;
    const double cy = sp * cxp + cp * cyp + (y0 + y1) / 2.0;
    const double a0 = std::atan2((yp - cyp) / ry, (xp - cxp) / rx);
    double da = std::atan2((-yp - cyp) / ry, (-xp - cxp) / rx) - a0;
    if (sweep && da < 0) da += 2 * pi;
    if (!sweep && da > 0) da -= 2 * pi;
    const int n = std::max(1, static_cast<int>(std::ceil(std::abs(da) / (pi / 2.0) - 1e-9)));
    const double step = da / n, kap = 4.0 / 3.0 * std::tan(step / 4.0);
    auto put = [&](double ux, double uy, double* dst) {
        dst[0] = cx + cp * rx * ux - sp * ry * uy;
        dst[1] = cy + sp * rx * ux + cp * ry * uy;
    };
    for (int i = 0; i < n; ++i) {
        const double t0 = a0 + step * i, t1 = t0 + step;
        NwPathSeg c; c.cmd = 'C';
        put(std::cos(t0) - kap * std::sin(t0), std::sin(t0) + kap * std::cos(t0), c.v);
        put(std::cos(t1) + kap * std::sin(t1), std::sin(t1) - kap * std::cos(t1), c.v + 2);
        put(std::cos(t1), std::sin(t1), c.v + 4);
        out.push_back(c);
    }
}

// Unknown commands or truncated numbers stop the parse and keep what was valid.
inline std::vector<NwPathSeg> nw_parse_path(const std::string& d) {
    std::vector<NwPathSeg> out;
    size_t i = 0;
    auto skip = [&]() {
        while (i < d.size() && (std::isspace(static_cast<unsigned char>(d[i])) || d[i] == ',')) ++i;
    };
    auto num = [&](double& v) -> bool {
        skip();
        if (i >= d.size()) return false;
        const char* b = d.c_str() + i;
        if (!(std::isdigit(static_cast<unsigned char>(*b)) || *b == '-' || *b == '+' || *b == '.')) return false;
        char* e = nullptr;
        v = std::strtod(b, &e);
        if (e == b || !std::isfinite(v)) return false;
        i += static_cast<size_t>(e - b);
        return true;
    };
    auto flag = [&](bool& f) -> bool { // arc flags may be packed together: "a5 5 0 0110 0"
        skip();
        if (i >= d.size() || (d[i] != '0' && d[i] != '1')) return false;
        f = d[i++] == '1';
        return true;
    };
    double cx = 0, cy = 0, sx = 0, sy = 0, px = 0, py = 0;
    char cmd = 0, prev = 0;
    while (true) {
        skip();
        if (i >= d.size()) break;
        if (std::isalpha(static_cast<unsigned char>(d[i]))) cmd = d[i++];
        else if (cmd == 0 || cmd == 'Z' || cmd == 'z') break;
        const bool rel = std::islower(static_cast<unsigned char>(cmd)) != 0;
        const char up = static_cast<char>(std::toupper(static_cast<unsigned char>(cmd)));
        if (up != 'M' && up != 'Z' && out.empty()) break; // path data must open with a move
        const double ox = rel ? cx : 0, oy = rel ? cy : 0;
        double a[6];
        NwPathSeg s;
        if (up == 'Z') {
            s.cmd = 'Z';
            out.push_back(s);
            cx = sx; cy = sy;
        } else if (up == 'M' || up == 'L' || up == 'T') {
            if (!num(a[0]) || !num(a[1])) break;
            const double nx = ox + a[0], ny = oy + a[1];
            if (up == 'T') {
                const bool q = prev == 'Q' || prev == 'T';
                px = q ? 2 * cx - px : cx;
                py = q ? 2 * cy - py : cy;
                s.cmd = 'C';
                s.v[0] = cx + 2.0 / 3.0 * (px - cx); s.v[1] = cy + 2.0 / 3.0 * (py - cy);
                s.v[2] = nx + 2.0 / 3.0 * (px - nx); s.v[3] = ny + 2.0 / 3.0 * (py - ny);
                s.v[4] = nx; s.v[5] = ny;
            } else {
                s.cmd = up;
                s.v[0] = nx; s.v[1] = ny;
            }
            out.push_back(s);
            cx = nx; cy = ny;
            if (up == 'M') { sx = cx; sy = cy; cmd = rel ? 'l' : 'L'; }
        } else if (up == 'H' || up == 'V') {
            if (!num(a[0])) break;
            if (up == 'H') cx = ox + a[0]; else cy = oy + a[0];
            s.cmd = 'L'; s.v[0] = cx; s.v[1] = cy;
            out.push_back(s);
        } else if (up == 'C' || up == 'S') {
            const int need = up == 'C' ? 6 : 4;
            bool ok = true;
            for (int k = 0; k < need && ok; ++k) ok = num(a[k]);
            if (!ok) break;
            s.cmd = 'C';
            int k = 0;
            if (up == 'C') { s.v[0] = ox + a[0]; s.v[1] = oy + a[1]; k = 2; }
            else {
                const bool c = prev == 'C' || prev == 'S';
                s.v[0] = c ? 2 * cx - px : cx;
                s.v[1] = c ? 2 * cy - py : cy;
            }
            px = s.v[2] = ox + a[k]; py = s.v[3] = oy + a[k + 1];
            cx = s.v[4] = ox + a[k + 2]; cy = s.v[5] = oy + a[k + 3];
            out.push_back(s);
        } else if (up == 'Q') {
            if (!num(a[0]) || !num(a[1]) || !num(a[2]) || !num(a[3])) break;
            px = ox + a[0]; py = oy + a[1];
            const double nx = ox + a[2], ny = oy + a[3];
            s.cmd = 'C';
            s.v[0] = cx + 2.0 / 3.0 * (px - cx); s.v[1] = cy + 2.0 / 3.0 * (py - cy);
            s.v[2] = nx + 2.0 / 3.0 * (px - nx); s.v[3] = ny + 2.0 / 3.0 * (py - ny);
            s.v[4] = nx; s.v[5] = ny;
            out.push_back(s);
            cx = nx; cy = ny;
        } else if (up == 'A') {
            bool large = false, sweep = false;
            if (!num(a[0]) || !num(a[1]) || !num(a[2]) || !flag(large) || !flag(sweep) ||
                !num(a[3]) || !num(a[4])) break;
            const double nx = ox + a[3], ny = oy + a[4];
            nw_arc_to_cubics(out, cx, cy, a[0], a[1], a[2], large, sweep, nx, ny);
            cx = nx; cy = ny;
        } else {
            break;
        }
        prev = up;
    }
    return out;
}

inline std::string nw_num(double v) {
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%.2f", std::isfinite(v) ? v : 0.0);
    return buf;
}

// Points -> path data. smooth = Catmull-Rom through every point.
inline std::string nw_points_to_path(const std::vector<std::pair<double, double>>& p, bool closed, bool smooth) {
    if (p.empty()) return "";
    auto xy = [](double x, double y) { return nw_num(x) + " " + nw_num(y); };
    const long n = static_cast<long>(p.size());
    std::string d = "M" + xy(p[0].first, p[0].second);
    auto at = [&](long i) -> const std::pair<double, double>& {
        if (closed) return p[static_cast<size_t>(((i % n) + n) % n)];
        return p[static_cast<size_t>(std::clamp(i, 0L, n - 1))];
    };
    const long last = (closed && smooth) ? n : n - 1;
    for (long i = 0; i < last; ++i) {
        const auto &b = at(i), &c = at(i + 1);
        if (!smooth) { d += " L" + xy(c.first, c.second); continue; }
        const auto &a = at(i - 1), &e = at(i + 2);
        d += " C" + xy(b.first + (c.first - a.first) / 6.0, b.second + (c.second - a.second) / 6.0) +
             " " + xy(c.first - (e.first - b.first) / 6.0, c.second - (e.second - b.second) / 6.0) +
             " " + xy(c.first, c.second);
    }
    if (closed) d += " Z";
    return d;
}

// ── Live window: input state shared with the script + event sink ──
struct NwEvent {
    std::string name;  // frame click press release move drag scroll key keyup action enter leave close
    std::string id;    // key name, or button / chip / hotzone action id
    double x = 0, y = 0;
    double dx = 0, dy = 0;
};

struct NwLiveState {
    double time = 0.0;
    double mouse_x = -1.0, mouse_y = -1.0;
    bool mouse_down = false;
    std::unordered_set<std::string> keys;
    std::string hovered;       // action id under the pointer
    std::string pressed;       // action id where the button went down
    std::vector<std::pair<double, double>> pending_tones; // hz, ms: played by the window layer
    bool close_requested = false;
};

struct DirectXWindowSpec;

// Decoupled from the interpreter so the window layer never sees script types.
struct NwLiveHost {
    NwLiveState* state = nullptr;
    std::function<void(const NwEvent&)> dispatch;
    std::function<bool(const std::string&)> handles;
    std::function<void(DirectXWindowSpec&)> sync; // copies what the script drew into the window
};

} // namespace looping
