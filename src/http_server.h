#pragma once
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#include "presets.h"
#include <atomic>
#include <thread>
#include <string>
#include <fstream>
#include <sstream>

inline std::atomic<bool> G_ENABLED{true};
inline std::atomic<bool> G_STOP_SERVER{false};
static constexpr int UI_PORT = 8841;

inline bool focus_existing_settings_window() {
    HWND found = nullptr;
    EnumWindows([](HWND hw, LPARAM lp) -> BOOL {
        if (!IsWindowVisible(hw)) return TRUE;
        wchar_t cls[64]{}, title[256]{};
        GetClassNameW(hw, cls, 64);
        if (wcscmp(cls, L"Chrome_WidgetWin_1") != 0) return TRUE;
        DWORD_PTR res = 0;
        if (!SendMessageTimeoutW(hw, WM_GETTEXT, 256, (LPARAM)title, SMTO_ABORTIFHUNG, 50, &res)) return TRUE;
        if (wcsncmp(title, L"Fluid Cursor", 12) == 0) {
            *(HWND*)lp = hw;
            return FALSE;
        }
        return TRUE;
    }, (LPARAM)&found);
    if (!found) return false;
    if (IsIconic(found)) ShowWindow(found, SW_RESTORE);
    else ShowWindow(found, SW_SHOW);
    SetForegroundWindow(found);
    return true;
}

inline bool open_settings_window() {
    if (focus_existing_settings_window()) return true;
    const wchar_t* edges[2] = {
        L"C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe",
        L"C:\\Program Files\\Microsoft\\Edge\\Application\\msedge.exe"
    };
    std::wstring edge;
    for (auto* p : edges) {
        if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES) { edge = p; break; }
    }
    if (!edge.empty()) {
        std::wstring prof = (PATHS.data_dir / L".ui-profile-local").wstring();
        std::wstring cmd = L"\"" + edge + L"\" --app=http://127.0.0.1:8841/ --window-size=1320,900"
                           L" \"--user-data-dir=" + prof + L"\""
                           L" --no-first-run --no-default-browser-check --disable-sync"
                           L" --disable-features=msImplicitSignin,msEdgeSigninPromo,msShowSyncConsent"
                           L" --disable-background-networking";
        STARTUPINFOW si{}; si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            return true;
        }
    }
    ShellExecuteW(nullptr, L"open", L"http://127.0.0.1:8841/", nullptr, nullptr, SW_SHOWNORMAL);
    return true;
}

inline bool is_ui_server_up() {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return false;
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(UI_PORT);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    bool ok = (connect(s, (sockaddr*)&a, sizeof(a)) == 0);
    closesocket(s);
    return ok;
}

inline void send_http(SOCKET c, int code, const std::string& ctype, const std::string& body) {
    const char* status = (code == 200) ? "OK" : (code == 400 ? "Bad Request" : (code == 403 ? "Forbidden" : "Not Found"));
    std::ostringstream hdr;
    hdr << "HTTP/1.1 " << code << " " << status << "\r\n"
        << "Content-Type: " << ctype << "\r\n"
        << "Cache-Control: no-store\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n\r\n";
    std::string h = hdr.str();
    send(c, h.data(), (int)h.size(), 0);
    size_t off = 0;
    while (off < body.size()) {
        int n = send(c, body.data() + off, (int)std::min<size_t>(65536, body.size() - off), 0);
        if (n <= 0) break;
        off += (size_t)n;
    }
}

inline bool read_file_bytes(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    std::ostringstream ss; ss << f.rdbuf();
    out = ss.str();
    return true;
}

inline void handle_http_client(SOCKET c) {
    DWORD tv = 3000;
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
    std::string req;
    char buf[4096];
    size_t hdr_end = std::string::npos;
    size_t content_len = 0;
    while (req.size() < 262144) {
        int n = recv(c, buf, sizeof(buf), 0);
        if (n <= 0) break;
        req.append(buf, n);
        if (hdr_end == std::string::npos) {
            hdr_end = req.find("\r\n\r\n");
            if (hdr_end != std::string::npos) {
                std::string hdrs = req.substr(0, hdr_end);
                std::string low = hdrs;
                for (auto& ch : low) ch = (char)std::tolower((unsigned char)ch);
                auto clp = low.find("content-length:");
                if (clp != std::string::npos) content_len = (size_t)std::strtoull(low.c_str() + clp + 15, nullptr, 10);
            }
        }
        if (hdr_end != std::string::npos && req.size() >= hdr_end + 4 + content_len) break;
    }
    if (hdr_end == std::string::npos) { closesocket(c); return; }

    std::string hdrs = req.substr(0, hdr_end);
    std::string body = req.substr(hdr_end + 4, content_len);
    std::istringstream ls(hdrs);
    std::string method, raw_path;
    ls >> method >> raw_path;
    auto qpos = raw_path.find('?');
    std::string path = (qpos == std::string::npos) ? raw_path : raw_path.substr(0, qpos);

    if (method == "GET") {
        if (path == "/" || path == "/index.html") {
            std::string data;
            if (read_file_bytes(PATHS.res_dir / L"ui.html", data)) send_http(c, 200, "text/html; charset=utf-8", data);
            else send_http(c, 404, "text/plain", "ui.html missing");
        } else if (path == "/icon.png" || path == "/icon-pink.png") {
            std::string data;
            if (read_file_bytes(PATHS.res_dir / path.substr(1), data)) send_http(c, 200, "image/png", data);
            else send_http(c, 404, "application/json", "{\"error\":\"no file\"}");
        } else if (path.rfind("/thumbs/", 0) == 0) {
            std::string name = fs::path(path).filename().string();
            std::string data;
            if (name.size() > 4 && name.substr(name.size()-4) == ".png" &&
                read_file_bytes(PATHS.res_dir / L"thumbs" / name, data)) {
                send_http(c, 200, "image/png", data);
            } else send_http(c, 404, "application/json", "{\"error\":\"no file\"}");
        } else if (path == "/api/state") {
            JVal r = JVal::obj();
            r["cfg"] = read_cfg_file();
            r["presets"] = get_presets_json();
            r["meta"] = get_meta_json();
            r["enabled"] = G_ENABLED.load();
            send_http(c, 200, "application/json", r.dump());
        } else {
            send_http(c, 404, "application/json", "{\"error\":\"not found\"}");
        }
    } else if (method == "POST") {
        // Check Origin header (same-origin only)
        std::string low = hdrs;
        for (auto& ch : low) ch = (char)std::tolower((unsigned char)ch);
        auto op = low.find("\r\norigin:");
        if (op != std::string::npos) {
            auto eol = low.find("\r\n", op + 9);
            std::string orig = low.substr(op + 9, eol - (op + 9));
            while (!orig.empty() && orig.front() == ' ') orig.erase(orig.begin());
            if (!orig.empty() && orig != "http://127.0.0.1:8841") {
                send_http(c, 403, "application/json", "{\"error\":\"origin\"}");
                closesocket(c);
                return;
            }
        }
        JVal data;
        if (!json_parse(body.empty() ? "{}" : body, data) || !data.isObj()) {
            send_http(c, 400, "application/json", "{\"error\":\"bad json\"}");
            closesocket(c);
            return;
        }
        if (path == "/api/config") {
            if (!data.has("params")) { send_http(c, 400, "application/json", "{\"error\":\"no params\"}"); }
            else {
                write_cfg_file(normalize_cfg(data));
                send_http(c, 200, "application/json", "{\"ok\":true}");
            }
        } else if (path == "/api/preset") {
            std::string key = data.str("key");
            if (!get_presets_json().has(key)) {
                send_http(c, 400, "application/json", "{\"error\":\"unknown preset\"}");
            } else {
                JVal cfg = read_cfg_file();
                cfg["preset"] = key;
                cfg["params"] = *get_presets_json().get(key);
                cfg["extra_layers"] = JVal::arr();
                write_cfg_file(cfg);
                JVal r = JVal::obj(); r["cfg"] = cfg;
                send_http(c, 200, "application/json", r.dump());
            }
        } else if (path == "/api/combo") {
            std::string ckey = data.str("key");
            const JVal* found = nullptr;
            if (auto* cs = get_meta_json().get("combos"); cs && cs->isArr()) {
                for (const auto& item : cs->a) if (item.str("key") == ckey) { found = &item; break; }
            }
            if (!found) {
                send_http(c, 400, "application/json", "{\"error\":\"unknown combo\"}");
            } else {
                JVal cfg = read_cfg_file();
                std::string bk = found->str("base", "rainbow");
                cfg["preset"] = bk;
                cfg["params"] = *get_presets_json().get(bk);
                JVal ex = JVal::arr();
                if (auto* arr = found->get("extra"); arr && arr->isArr()) {
                    for (const auto& k : arr->a) {
                        if (k.type == JVal::JSTR && get_presets_json().has(k.s)) {
                            JVal l = JVal::obj();
                            l["preset"] = k.s;
                            l["params"] = *get_presets_json().get(k.s);
                            ex.a.push_back(std::move(l));
                        }
                    }
                }
                cfg["extra_layers"] = ex;
                cfg["click_effect"] = found->str("click_effect", "ring");
                cfg["click_ring"] = (cfg.str("click_effect") != "none");
                write_cfg_file(cfg);
                JVal r = JVal::obj(); r["cfg"] = cfg;
                send_http(c, 200, "application/json", r.dump());
            }
        } else if (path == "/api/enabled") {
            G_ENABLED.store(data.boolean("enabled", true));
            JVal r = JVal::obj(); r["enabled"] = G_ENABLED.load();
            send_http(c, 200, "application/json", r.dump());
        } else {
            send_http(c, 404, "application/json", "{\"error\":\"not found\"}");
        }
    } else {
        send_http(c, 404, "text/plain", "method");
    }
    closesocket(c);
}

inline void start_http_server_thread() {
    std::thread([]() {
        SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (srv == INVALID_SOCKET) return;
        int opt = 1;
        setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
        sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(UI_PORT);
        inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
        if (bind(srv, (sockaddr*)&a, sizeof(a)) != 0 || listen(srv, 16) != 0) {
            closesocket(srv); return;
        }
        while (!G_STOP_SERVER.load()) {
            fd_set fds; FD_ZERO(&fds); FD_SET(srv, &fds);
            timeval tv{0, 200000};
            if (select(0, &fds, nullptr, nullptr, &tv) > 0) {
                SOCKET c = accept(srv, nullptr, nullptr);
                if (c != INVALID_SOCKET) std::thread(handle_http_client, c).detach();
            }
        }
        closesocket(srv);
    }).detach();
}
