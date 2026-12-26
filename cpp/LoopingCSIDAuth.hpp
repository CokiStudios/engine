// ═══════════════════════════════════════════════════════════════
//  LoopingCSIDAuth.hpp — CS ID para `looping auth` y csid.*
//  Canjea el código con el servidor de CS ID (PKCE S256) y confirma
//  la identidad con /api/oauth/userinfo. Nunca fabrica un usuario:
//  sin respuesta del servidor no hay sesión.
// ═══════════════════════════════════════════════════════════════
#pragma once

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <map>
#include <optional>
#include <string>

#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
#include <fcntl.h>
#include <unistd.h>
#endif

namespace LoopingCSID {

inline constexpr const char* kClientId = "c0c11009-4ce0-4b11-8a01-1009c0c1e001";
inline constexpr const char* kRedirectUri = "https://cokistudios.com/client-demo";
inline constexpr const char* kRedirectUriEncoded = "https%3A%2F%2Fcokistudios.com%2Fclient-demo";
inline constexpr const char* kTokenChars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.";
inline constexpr const char* kCodeChars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
inline constexpr const char* kHexChars = "0123456789abcdef";
inline constexpr const char* kOriginChars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789:/.-";

using Fields = std::map<std::string, std::string>;

struct Outcome {
    bool ok = false;
    std::string error;
    Fields fields;
};

inline bool only(const std::string& s, const char* allowed) {
    return !s.empty() && s.find_first_not_of(allowed) == std::string::npos;
}

// Por defecto, cokistudios.com. LOOPING_CSID_ORIGIN sirve para probar contra un servidor local.
inline std::string origin() {
    const char* env = std::getenv("LOOPING_CSID_ORIGIN");
    std::string o = (env && *env) ? env : "https://cokistudios.com";
    while (!o.empty() && o.back() == '/') o.pop_back();
    bool secure = o.rfind("https://", 0) == 0;
    bool loopback = o.rfind("http://127.0.0.1", 0) == 0 || o.rfind("http://localhost", 0) == 0;
    if ((secure || loopback) && only(o, kOriginChars)) return o;
    return "https://cokistudios.com";
}

inline std::string session_path() {
    const char* home = std::getenv("HOME");
    if (!home || !*home) home = std::getenv("USERPROFILE");
    std::string base = (home && *home) ? home : ".";
    return base + "/.looping_csid_auth";
}

// Lee un JSON plano: valores de texto, números y literales
inline Fields parse_fields(const std::string& json) {
    Fields out;
    size_t i = 0;
    while ((i = json.find('"', i)) != std::string::npos) {
        size_t end = json.find('"', i + 1);
        if (end == std::string::npos) break;
        std::string key = json.substr(i + 1, end - i - 1);
        i = end + 1;
        size_t colon = json.find_first_not_of(" \t\r\n", i);
        if (colon == std::string::npos || json[colon] != ':') continue;
        size_t v = json.find_first_not_of(" \t\r\n", colon + 1);
        if (v == std::string::npos) break;
        if (json[v] == '"') {
            std::string val;
            size_t j = v + 1;
            for (; j < json.size() && json[j] != '"'; ++j) {
                if (json[j] == '\\' && j + 1 < json.size()) ++j;
                val += json[j];
            }
            out[key] = val;
            i = j + 1;
        } else {
            size_t stop = json.find_first_of(",}", v);
            out[key] = json.substr(v, stop == std::string::npos ? std::string::npos : stop - v);
            i = (stop == std::string::npos) ? json.size() : stop;
        }
    }
    return out;
}

struct HttpReply {
    int status = 0;
    std::string body;
};

// Llama a curl (incluido en macOS, Linux y Windows 10+). Los argumentos los arma este archivo.
inline std::optional<HttpReply> curl(const std::string& args) {
#if defined(__EMSCRIPTEN__)
    (void)args;
    return std::nullopt;
#else
    std::string cmd = "curl -sS --max-time 20 -w \"\\n%{http_code}\" " + args;
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return std::nullopt;
    std::string out;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, pipe)) > 0) out.append(buf, n);
    pclose(pipe);
    size_t nl = out.rfind('\n');
    if (nl == std::string::npos) return std::nullopt;
    HttpReply reply;
    reply.body = out.substr(0, nl);
    try {
        reply.status = std::stoi(out.substr(nl + 1));
    } catch (...) {
        return std::nullopt;
    }
    return reply;
#endif
}

inline Outcome failure_from(const std::optional<HttpReply>& reply, const char* what) {
    Outcome o;
    if (!reply) {
        o.error = std::string(what) + ": could not reach CS ID";
        return o;
    }
    Fields f = parse_fields(reply->body);
    auto it = f.find("error_description");
    if (it == f.end()) it = f.find("error");
    o.error = (it != f.end()) ? it->second : std::string(what) + " (HTTP " + std::to_string(reply->status) + ")";
    return o;
}

// Canjea el código en /api/oauth/token. El verifier nunca sale de esta máquina salvo en esta llamada.
inline Outcome exchange_code(const std::string& code, const std::string& verifier) {
    Outcome o;
    if (!only(code, kCodeChars) || !only(verifier, kHexChars)) {
        o.error = "the code does not look like a CS ID code";
        return o;
    }
    std::string body = "{\\\"grant_type\\\":\\\"authorization_code\\\",\\\"code\\\":\\\"" + code +
                       "\\\",\\\"client_id\\\":\\\"" + kClientId +
                       "\\\",\\\"redirect_uri\\\":\\\"" + kRedirectUri +
                       "\\\",\\\"code_verifier\\\":\\\"" + verifier + "\\\"}";
    auto reply = curl("-X POST -H \"Content-Type: application/json\" -d \"" + body + "\" \"" + origin() + "/api/oauth/token\"");
    if (!reply || reply->status != 200) return failure_from(reply, "token exchange failed");
    Fields f = parse_fields(reply->body);
    if (f["access_token"].empty()) {
        o.error = "the server did not return an access token";
        return o;
    }
    o.ok = true;
    o.fields = f;
    return o;
}

// Pide al servidor quién es el dueño del token. Solo devuelve datos si el servidor los confirma.
inline Outcome userinfo(const std::string& token) {
    Outcome o;
    if (!only(token, kTokenChars)) {
        o.error = "malformed token";
        return o;
    }
    auto reply = curl("-H \"Authorization: Bearer " + token + "\" \"" + origin() + "/api/oauth/userinfo\"");
    if (!reply || reply->status != 200) return failure_from(reply, "userinfo failed");
    o.ok = true;
    o.fields = parse_fields(reply->body);
    return o;
}

inline Fields load_session() {
    Fields f;
    std::ifstream in(session_path());
    std::string line;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq != std::string::npos) f[line.substr(0, eq)] = line.substr(eq + 1);
    }
    return f;
}

// Guarda solo lo necesario: el token y los datos que el servidor confirmó. Sin verifier ni código.
inline bool save_session(const Fields& f) {
    std::string path = session_path();
    std::string content;
    for (const auto& [k, v] : f) content += k + "=" + v + "\n";
#if defined(_WIN32) || defined(__EMSCRIPTEN__)
    std::ofstream out(path, std::ios::trunc);
    if (!out) return false;
    out << content;
    return true;
#else
    std::remove(path.c_str());
    int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return false;
    bool ok = write(fd, content.data(), content.size()) == static_cast<ssize_t>(content.size());
    close(fd);
    return ok;
#endif
}

// Identidad vigente: la sesión no caducó y el servidor la acepta.
inline Outcome verified_identity() {
    Outcome o;
    Fields session = load_session();
    if (session.empty() || session["access_token"].empty()) {
        o.error = "not logged in";
        return o;
    }
    std::time_t expires = static_cast<std::time_t>(std::strtoll(session["expires_at"].c_str(), nullptr, 10));
    if (expires <= std::time(nullptr)) {
        o.error = "session expired";
        return o;
    }
    Outcome info = userinfo(session["access_token"]);
    if (!info.ok) return info;
    info.fields["access_token"] = session["access_token"];
    info.fields["expires_at"] = session["expires_at"];
    return info;
}

}  // namespace LoopingCSID
