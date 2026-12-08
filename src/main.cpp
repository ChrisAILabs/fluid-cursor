#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <wtsapi32.h>
#include <mmsystem.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <array>
#include <map>
#include <chrono>
#include <thread>
#include <random>
#include <algorithm>
#include <filesystem>

#include "gl_loader.h"
#include "shaders.h"
#include "json_mini.h"
#include "presets.h"
#include "particles.h"
#include "http_server.h"

extern "C" {
    __declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

#define IDI_APPICON 101
#define WM_TRAYICON (WM_USER + 100)
#define ID_TRAY_SETTINGS 2001
#define ID_TRAY_TOGGLE   2002
#define ID_TRAY_QUIT     2003
#define HK_TOGGLE   1
#define HK_SETTINGS 2
#define HK_QUIT     3

struct MonInfo { int l, t, r, b; bool primary; };

static std::vector<MonInfo> enum_monitors() {
    std::vector<MonInfo> out;
    EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR hm, HDC, LPRECT, LPARAM lp) -> BOOL {
        MONITORINFO mi{}; mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(hm, &mi)) {
            auto* v = (std::vector<MonInfo>*)lp;
            v->push_back({mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right, mi.rcMonitor.bottom,
                          (mi.dwFlags & MONITORINFOF_PRIMARY) != 0});
        }
        return TRUE;
    }, (LPARAM)&out);
    if (out.empty()) out.push_back({0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), true});
    return out;
}

static bool fullscreen_app_rect(HWND own, RECT& outRect) {
    // Pure non-blocking Win32 check (NEVER call SHQueryUserNotificationState -> avoids AppHangXProcB1 on explorer.exe!)
    HWND fg = GetForegroundWindow();
    if (!fg || fg == own || fg == GetDesktopWindow() || fg == GetShellWindow()) return false;
    wchar_t cls[64]{};
    if (GetClassNameW(fg, cls, 64)) {
        if (wcscmp(cls, L"Progman") == 0 || wcscmp(cls, L"WorkerW") == 0 ||
            wcscmp(cls, L"Shell_TrayWnd") == 0 || wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0)
            return false;
    }
    LONG style = GetWindowLongW(fg, GWL_STYLE);
    if ((style & WS_CAPTION) == WS_CAPTION) return false; // normal titled window, not exclusive/borderless fullscreen
    RECT wr{};
    if (!GetWindowRect(fg, &wr)) return false;
    MONITORINFO mi{}; mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST), &mi)) return false;
    if (wr.left <= mi.rcMonitor.left && wr.top <= mi.rcMonitor.top &&
        wr.right >= mi.rcMonitor.right && wr.bottom >= mi.rcMonitor.bottom) {
        outRect = mi.rcMonitor;
        return true;
    }
    return false;
}

static std::array<float,3> hex_rgb(const std::string& h) {
    std::string s = (!h.empty() && h[0] == '#') ? h.substr(1) : h;
    if (s.size() < 6) return {1.f, 1.f, 1.f};
    unsigned int v = (unsigned int)std::strtoul(s.substr(0, 6).c_str(), nullptr, 16);
    return {((v >> 16) & 255) / 255.f, ((v >> 8) & 255) / 255.f, (v & 255) / 255.f};
}

static std::array<float,3> norm3(std::array<float,3> c) {
    float m = std::max({c[0], c[1], c[2]});
    if (m <= 1e-6f) m = 1.f;
    return {c[0]/m, c[1]/m, c[2]/m};
}

static std::array<float,3> hsv_rgb(float h, float s, float v) {
    h = h - std::floor(h);
    float f = h * 6.0f;
    int i = (int)std::floor(f);
    float q = f - i;
    float p = v * (1.f - s), t1 = v * (1.f - s * q), t2 = v * (1.f - s * (1.f - q));
    switch (i % 6) {
        case 0: return {v, t2, p};
        case 1: return {t1, v, p};
        case 2: return {p, v, t2};
        case 3: return {p, t1, v};
        case 4: return {t2, p, v};
        default: return {v, p, t1};
    }
}

struct GLProgram {
    GLuint id = 0;
    std::map<std::string, GLint> u;
    void create(GLuint vs, const std::string& fsrc) {
        std::string full = std::string(SHADER_F_HDR) + fsrc;
        const char* p = full.c_str();
        GLuint fs = G.CreateShader(GL_FRAGMENT_SHADER);
        G.ShaderSource(fs, 1, &p, nullptr);
        G.CompileShader(fs);
        id = G.CreateProgram();
        G.AttachShader(id, vs);
        G.AttachShader(id, fs);
        G.BindAttribLocation(id, 0, "aPosition");
        G.LinkProgram(id);
        G.DeleteShader(fs);
    }
    GLProgram& bind() { G.UseProgram(id); return *this; }
    GLint loc(const char* name) {
        auto it = u.find(name);
        if (it != u.end()) return it->second;
        GLint l = G.GetUniformLocation(id, name);
        u[name] = l;
        return l;
    }
};

struct Target {
    int w = 0, h = 0;
    float tsx = 0, tsy = 0;
    GLuint tex = 0, fbo = 0;
    void create(int W, int H, GLint ifmt, GLenum fmt, GLint filt, GLenum typ = GL_HALF_FLOAT) {
        w = W; h = H; tsx = 1.f / W; tsy = 1.f / H;
        glGenTextures(1, &tex);
        G.ActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filt);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filt);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, ifmt, W, H, 0, fmt, typ, nullptr);
        G.GenFramebuffers(1, &fbo);
        G.BindFramebuffer(GL_FRAMEBUFFER, fbo);
        G.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        clear();
    }
    void clear() {
        G.BindFramebuffer(GL_FRAMEBUFFER, fbo);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    int attach(int unit) const {
        G.ActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, tex);
        return unit;
    }
    void dispose() {
        if (tex) { glDeleteTextures(1, &tex); tex = 0; }
        if (fbo) { G.DeleteFramebuffers(1, &fbo); fbo = 0; }
    }
};

struct DoubleTarget {
    Target a, b;
    Target* read = &a;
    Target* write = &b;
    int w = 0, h = 0;
    float tsx = 0, tsy = 0;
    void create(int W, int H, GLint ifmt, GLenum fmt, GLint filt, GLenum typ = GL_HALF_FLOAT) {
        a.create(W, H, ifmt, fmt, filt, typ);
        b.create(W, H, ifmt, fmt, filt, typ);
        read = &a; write = &b;
        w = W; h = H; tsx = a.tsx; tsy = a.tsy;
    }
    void swap() { std::swap(read, write); }
    void clear() { a.clear(); b.clear(); }
    void dispose() { a.dispose(); b.dispose(); }
};

static std::atomic<bool> G_QUIT{false};
static std::atomic<bool> G_OPEN_SETTINGS{false};
static std::atomic<bool> G_DISPLAY_CHANGED{false};
static std::atomic<bool> G_SESSION_LOCKED{false};
static UINT G_WM_TASKBAR_CREATED = 0;
static NOTIFYICONDATAW G_NID{};
static bool G_TRAY_ADDED = false;

static LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_HOTKEY) {
        if (wp == HK_TOGGLE) G_ENABLED.store(!G_ENABLED.load());
        else if (wp == HK_SETTINGS) G_OPEN_SETTINGS.store(true);
        else if (wp == HK_QUIT) G_QUIT.store(true);
        return 0;
    }
    if (msg == WM_TRAYICON) {
        if (lp == WM_LBUTTONDBLCLK) {
            G_OPEN_SETTINGS.store(true);
        } else if (lp == WM_RBUTTONUP) {
            HMENU menu = CreatePopupMenu();
            AppendMenuW(menu, MF_STRING, ID_TRAY_SETTINGS, L"Open Settings (Ctrl+Alt+S)");
            AppendMenuW(menu, MF_STRING | (G_ENABLED.load() ? MF_CHECKED : 0), ID_TRAY_TOGGLE, L"Effect On (Ctrl+Alt+F)");
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(menu, MF_STRING, ID_TRAY_QUIT, L"Quit Fluid Cursor (Ctrl+Alt+Q)");
            POINT pt; GetCursorPos(&pt);
            SetForegroundWindow(hwnd);
            int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
            PostMessageW(hwnd, WM_NULL, 0, 0);
            DestroyMenu(menu);
            if (cmd == ID_TRAY_SETTINGS) G_OPEN_SETTINGS.store(true);
            else if (cmd == ID_TRAY_TOGGLE) G_ENABLED.store(!G_ENABLED.load());
            else if (cmd == ID_TRAY_QUIT) G_QUIT.store(true);
        }
        return 0;
    }
    if (G_WM_TASKBAR_CREATED && msg == G_WM_TASKBAR_CREATED) {
        if (G_NID.hWnd == hwnd) {
            G_TRAY_ADDED = Shell_NotifyIconW(NIM_ADD, &G_NID) == TRUE;
        }
        return 0;
    }
    if (msg == WM_WTSSESSION_CHANGE) {
        if (wp == WTS_SESSION_LOCK) {
            G_SESSION_LOCKED.store(true);
        } else if (wp == WTS_SESSION_UNLOCK || wp == WTS_CONSOLE_CONNECT) {
            G_SESSION_LOCKED.store(false);
            G_DISPLAY_CHANGED.store(true);
        }
        return 0;
    }
    if (msg == WM_DISPLAYCHANGE || (msg == WM_POWERBROADCAST && (wp == PBT_APMRESUMEAUTOMATIC || wp == PBT_APMRESUMESUSPEND))) {
        G_DISPLAY_CHANGED.store(true);
        return 0;
    }
    if (msg == WM_DESTROY || msg == WM_CLOSE) {
        G_QUIT.store(true);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static bool init_wgl_extensions(HINSTANCE hInst) {
    WNDCLASSW wc{}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = hInst; wc.lpszClassName = L"FCDummyGL";
    RegisterClassW(&wc);
    HWND dw = CreateWindowExW(0, L"FCDummyGL", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1, 1, nullptr, nullptr, hInst, nullptr);
    if (!dw) return false;
    HDC dc = GetDC(dw);
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize = sizeof(pfd); pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA; pfd.cColorBits = 32; pfd.cAlphaBits = 8;
    int pf = ChoosePixelFormat(dc, &pfd);
    SetPixelFormat(dc, pf, &pfd);
    HGLRC rc = wglCreateContext(dc);
    wglMakeCurrent(dc, rc);
    bool ok = G.loadWgl();
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(rc);
    ReleaseDC(dw, dc);
    DestroyWindow(dw);
    UnregisterClassW(L"FCDummyGL", hInst);
    return ok;
}

static bool is_fluid_mode(int m) { return (m >= 0 && m <= 3) || (m >= 21 && m <= 24); }
static bool is_water_mode(int m) { return m == 4; }
static bool is_particle_mode(int m) { return (m >= 5 && m <= 20) || (m >= 25 && m <= 29); }
static int particle_kind_of(int m) { return m >= 25 ? (m - 9) : (m - 5); }

struct FluidApp {
    HWND hwnd = nullptr;
    HDC hdc = nullptr;
    HGLRC hglrc = nullptr;
    JVal cfg;
    fs::file_time_type cfg_mtime{};
    bool has_mtime = false;
    std::vector<MonInfo> mons;
    int ox = 0, oy = 0, W = 0, H = 0, refW = 1920, refH = 1080;
    std::vector<float> mon_uv;

    GLProgram pSplat, pAdvect, pDiv, pCurl, pVort, pGrav, pPres, pGrad, pScale, pDisp, pWave, pDrop;
    GLuint vao = 0, vb = 0, ib = 0;
    DoubleTarget dye, vel, prs, wave;
    Target divT, curlT;
    int tSim = 0, tDye = 0, tRip = 0;
    ParticleSystem parts, rings, clickFx, extraParts[2];
    double extraCarry[2] = {0.0, 0.0};
    int lastExtraMode[2] = {-1, -1};
    int lastClickKind = -1;
    float px = 0.5f, py = 0.5f, cx = 0.5f, cy = 0.5f;
    bool moved = false, inited = false;
    double emit_carry = 0.0;
    std::chrono::steady_clock::time_point t0;
    std::mt19937 rng{std::random_device{}()};
    bool restart = false;

    double elapsed() const {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    }

    void res_for(int e, int& rw, int& rh) const {
        double a = (double)W / (double)H;
        if (a < 1.0) a = 1.0 / a;
        int r = e, t = (int)std::llround(e * a);
        if (W > H) { rw = t; rh = r; } else { rw = r; rh = t; }
    }

    void make_targets() {
        int s = cfg.integer("sim_resolution", 128);
        int d = cfg.integer("dye_resolution", 1024);
        int r = cfg.integer("ripple_resolution", 512);
        if (s == tSim && d == tDye && r == tRip) return;
        if (tSim) {
            dye.dispose(); vel.dispose(); divT.dispose(); curlT.dispose(); prs.dispose(); wave.dispose();
        }
        tSim = s; tDye = d; tRip = r;
        int sw, sh, dw, dh, ww, wh;
        res_for(s, sw, sh); res_for(d, dw, dh); res_for(r, ww, wh);
        dye.create(dw, dh, GL_RGBA16F, GL_RGBA, GL_LINEAR);
        vel.create(sw, sh, GL_RG16F, GL_RG, GL_LINEAR);
        divT.create(sw, sh, GL_R16F, GL_RED, GL_NEAREST);
        curlT.create(sw, sh, GL_R16F, GL_RED, GL_NEAREST);
        prs.create(sw, sh, GL_R16F, GL_RED, GL_NEAREST);
        wave.create(ww, wh, GL_RG32F, GL_RG, GL_LINEAR, GL_FLOAT);
    }

    void reset_sim() {
        dye.clear(); vel.clear(); prs.clear(); wave.clear();
        parts.clear(); rings.clear(); clickFx.clear();
        extraParts[0].clear(); extraParts[1].clear();
    }

    void set_mon(GLProgram& q) {
        int n = (int)mon_uv.size() / 4;
        if (n > 0) G.Uniform4fv(q.loc("uMon"), n, mon_uv.data());
        G.Uniform1i(q.loc("uMonN"), n);
        G.Uniform1i(q.loc("uClip"), (cfg.boolean("keep_on_monitor", true) && n > 1) ? 1 : 0);
    }

    void blit(Target* t) {
        if (t) { glViewport(0, 0, t->w, t->h); G.BindFramebuffer(GL_FRAMEBUFFER, t->fbo); }
        else { glViewport(0, 0, W, H); G.BindFramebuffer(GL_FRAMEBUFFER, 0); }
        G.BindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);
    }

    void clear_screen() {
        G.BindFramebuffer(GL_FRAMEBUFFER, 0);
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    std::pair<std::array<float,3>, std::array<float,3>> colors_for_params(const JVal& params, double offset = 0.0) {
        const JVal& cols = *params.get("colors");
        std::string mode = cols.str("mode", "rainbow");
        double t = elapsed() * cols.num("cycle_speed", 0.1);
        if (mode == "rainbow") {
            float h = (float)std::fmod(t + offset, 1.0);
            return {hsv_rgb(h, 0.85f, 1.0f), hsv_rgb((float)std::fmod(h + 0.12, 1.0), 0.85f, 1.0f)};
        }
        auto c1 = hex_rgb(cols.str("c1", "#ffffff"));
        auto c2 = hex_rgb(cols.str("c2", "#ffffff"));
        if (mode == "layers2" || mode == "layers3") return {{1.f, 1.f, 1.f}, c2};
        if (mode == "gradient") {
            float k = 0.5f + 0.5f * (float)std::sin(6.28318530718 * (t + offset));
            return {{c1[0]*(1-k)+c2[0]*k, c1[1]*(1-k)+c2[1]*k, c1[2]*(1-k)+c2[2]*k}, c2};
        }
        return {c1, c2};
    }

    std::pair<std::array<float,3>, std::array<float,3>> colors_now(double offset = 0.0) {
        return colors_for_params(*cfg.get("params"), offset);
    }

    std::vector<std::array<float,3>> particle_colors_for(const JVal& params) {
        const JVal& cols = *params.get("colors");
        std::string mode = cols.str("mode", "rainbow");
        if (mode == "rainbow") {
            std::vector<std::array<float,3>> out;
            for (int k = 0; k < 6; ++k) out.push_back(colors_for_params(params, k * 0.13).first);
            return out;
        }
        auto c1 = hex_rgb(cols.str("c1", "#ffffff"));
        auto c2 = hex_rgb(cols.str("c2", "#ffffff"));
        if (mode == "gradient") return {c1, c2, {(c1[0]+c2[0])*0.5f, (c1[1]+c2[1])*0.5f, (c1[2]+c2[2])*0.5f}};
        if (mode == "layers2") return {c1, c2};
        if (mode == "layers3") return {c1, c2, hex_rgb(cols.str("c3", "#ffffff"))};
        return {c1};
    }

    std::vector<std::array<float,3>> particle_colors() {
        return particle_colors_for(*cfg.get("params"));
    }

    void splat_params(const JVal& p, float x, float y, float dx, float dy, float dyeAmt, std::array<float,3> color) {
        if (is_water_mode(p.integer("mode", 0))) {
            auto& q = pDrop.bind();
            set_mon(q);
            G.Uniform2f(q.loc("texelSize"), wave.tsx, wave.tsy);
            G.Uniform1i(q.loc("uTarget"), wave.read->attach(0));
            G.Uniform1f(q.loc("aspectRatio"), (float)W / (float)H);
            G.Uniform2f(q.loc("point"), x, y);
            G.Uniform1f(q.loc("radius"), (float)p.num("splat_radius", 0.0004));
            G.Uniform1f(q.loc("strength"), -dyeAmt * (float)p.num("amount", 0.12) * 0.6f);
            blit(wave.write); wave.swap();
            return;
        }
        auto& s = pSplat.bind();
        set_mon(s);
        G.Uniform2f(s.loc("texelSize"), vel.tsx, vel.tsy);
        G.Uniform1i(s.loc("uTarget"), vel.read->attach(0));
        G.Uniform1f(s.loc("aspectRatio"), (float)W / (float)H);
        G.Uniform2f(s.loc("point"), x, y);
        G.Uniform3f(s.loc("color"), dx, dy, 0.f);
        G.Uniform1f(s.loc("radius"), (float)p.num("splat_radius", 0.0014));
        blit(vel.write); vel.swap();

        auto c = norm3(color);
        float a = dyeAmt * (float)p.num("amount", 1.0);
        G.Uniform1i(s.loc("uTarget"), dye.read->attach(0));
        G.Uniform3f(s.loc("color"), c[0]*a, c[1]*a, c[2]*a);
        G.Uniform1f(s.loc("radius"), (float)p.num("dye_radius", 0.00014));
        blit(dye.write); dye.swap();
    }

    void splat(float x, float y, float dx, float dy, float dyeAmt, std::array<float,3> color) {
        splat_params(*cfg.get("params"), x, y, dx, dy, dyeAmt, color);
    }

    void emit_layer_move(const JVal& p, ParticleSystem& ps, double& carry, float dx, float dy) {
        int mode = p.integer("mode", 0);
        if (is_particle_mode(mode)) {
            float x0 = px * W, y0 = (1.f - py) * H;
            float x1 = cx * W, y1 = (1.f - cy) * H;
            double dist = std::hypot(x1 - x0, y1 - y0);
            int kind = particle_kind_of(mode);
            if (kind == ParticleSystem::HALO) {
                int want = std::clamp((int)std::llround(4.0 * p.num("amount", 1.0)), 2, 14);
                if ((int)ps.ps.size() < want) ps.emit(kind, x0, y0, x1, y1, want - (int)ps.ps.size(), p, particle_colors_for(p), false);
                return;
            }
            carry += dist * p.num("p_rate", 0.05) * p.num("amount", 1.0);
            int cnt = (int)carry;
            carry -= cnt;
            if (cnt > 0) ps.emit(kind, x0, y0, x1, y1, std::min(cnt, 80), p, particle_colors_for(p), false);
            return;
        }
        float ndx = dx * (float)W / (float)refW;
        float ndy = dy * (float)H / (float)refH;
        float r = std::hypot(ndx, ndy);
        int n = std::min((int)std::ceil(r / 0.004f), 24);
        if (n < 1) n = 1;
        float dyeAmt = std::min(0.18f + 4.0f * r, 0.55f);
        float f = (float)p.num("force", 600.0);
        auto col = colors_for_params(p).first;
        for (int i = 1; i <= n; ++i) {
            float a = (float)i / (float)n;
            splat_params(p, px + dx*a, py + dy*a, f*ndx, f*ndy, dyeAmt, col);
        }
    }

    void move_splats() {
        float dx = cx - px, dy = cy - py;
        if (dx == 0.f && dy == 0.f) return;
        emit_layer_move(*cfg.get("params"), parts, emit_carry, dx, dy);
        if (auto* ex = cfg.get("extra_layers"); ex && ex->isArr()) {
            for (size_t i = 0; i < ex->a.size() && i < 2; ++i) {
                if (auto* ep = ex->a[i].get("params")) {
                    // Allow water over fluid, or particles over anything; skip 2nd Navier-Stokes fluid
                    int em = ep->integer("mode", 0);
                    int bm = cfg.get("params")->integer("mode", 0);
                    if (is_fluid_mode(em) && is_fluid_mode(bm)) continue;
                    emit_layer_move(*ep, extraParts[i], extraCarry[i], dx, dy);
                }
            }
        }
        px = cx; py = cy;
    }

    void burst() {
        const JVal& p = *cfg.get("params");
        float x = cx * W, y = (1.f - cy) * H;
        std::string cfx = cfg.str("click_effect", cfg.boolean("click_ring", true) ? "ring" : "none");
        auto cols = particle_colors();
        if (cfx == "ring") {
            rings.ring(x, y, p, cols[0]);
        } else if (cfx == "firework") {
            if (lastClickKind != ParticleSystem::SPARKLES) { clickFx.clear(); lastClickKind = ParticleSystem::SPARKLES; }
            std::vector<std::array<float,3>> fwCols = {
                {1.f,0.35f,0.75f},{0.25f,0.88f,1.f},{1.f,0.85f,0.25f},{0.45f,1.f,0.55f},{0.7f,0.45f,1.f}
            };
            clickFx.firework(x, y, p, fwCols);
        } else if (cfx == "heart_pop") {
            if (lastClickKind != ParticleSystem::HEARTS) { clickFx.clear(); lastClickKind = ParticleSystem::HEARTS; }
            std::vector<std::array<float,3>> hCols = {{1.f,0.3f,0.55f},{1.f,0.62f,0.78f},{1.f,0.85f,0.92f}};
            clickFx.emit(ParticleSystem::HEARTS, x, y, x, y, 16, p, hCols, true);
        } else if (cfx == "lightning") {
            if (lastClickKind != ParticleSystem::LIGHTNING) { clickFx.clear(); lastClickKind = ParticleSystem::LIGHTNING; }
            std::vector<std::array<float,3>> lCols = {{0.55f,0.85f,1.f},{1.f,1.f,1.f}};
            for (int i = 0; i < 4; ++i) clickFx.bolt(x, y, p, lCols);
        }
        if (!cfg.boolean("click_burst", true)) return;
        int mode = p.integer("mode", 0);
        if (is_particle_mode(mode)) {
            int kind = particle_kind_of(mode);
            if (kind != ParticleSystem::HALO) parts.emit(kind, x, y, x, y, 26, p, cols, true);
            return;
        }
        std::uniform_real_distribution<float> ud(0.f, 1.f);
        for (int i = 0; i < 10; ++i) {
            float ang = ud(rng) * 6.2831853f;
            float sp = 400.f + 500.f * ud(rng);
            splat(cx, cy, std::cos(ang)*sp, std::sin(ang)*sp, 0.5f, colors_now(i * 0.03).first);
        }
    }

    void step_fluid(const JVal& c, float dt) {
        auto& qCurl = pCurl.bind();
        G.Uniform2f(qCurl.loc("texelSize"), vel.tsx, vel.tsy);
        G.Uniform1i(qCurl.loc("uVelocity"), vel.read->attach(0));
        blit(&curlT);

        auto& qVort = pVort.bind();
        G.Uniform2f(qVort.loc("texelSize"), vel.tsx, vel.tsy);
        G.Uniform1i(qVort.loc("uVelocity"), vel.read->attach(0));
        G.Uniform1i(qVort.loc("uCurl"), curlT.attach(1));
        G.Uniform1f(qVort.loc("curl"), (float)c.num("curl", 8.0));
        G.Uniform1f(qVort.loc("dt"), dt);
        blit(vel.write); vel.swap();

        auto& qGrav = pGrav.bind();
        G.Uniform2f(qGrav.loc("texelSize"), vel.tsx, vel.tsy);
        G.Uniform1i(qGrav.loc("uVelocity"), vel.read->attach(0));
        G.Uniform1i(qGrav.loc("uDye"), dye.read->attach(1));
        G.Uniform1f(qGrav.loc("gravity"), (float)c.num("gravity", 0.0));
        G.Uniform1f(qGrav.loc("dt"), dt);
        blit(vel.write); vel.swap();

        auto& qDiv = pDiv.bind();
        set_mon(qDiv);
        G.Uniform2f(qDiv.loc("texelSize"), vel.tsx, vel.tsy);
        G.Uniform1i(qDiv.loc("uVelocity"), vel.read->attach(0));
        blit(&divT);

        auto& qScale = pScale.bind();
        G.Uniform1i(qScale.loc("uTexture"), prs.read->attach(0));
        G.Uniform1f(qScale.loc("value"), 0.8f);
        blit(prs.write); prs.swap();

        auto& qPres = pPres.bind();
        set_mon(qPres);
        G.Uniform2f(qPres.loc("texelSize"), vel.tsx, vel.tsy);
        G.Uniform1i(qPres.loc("uDivergence"), divT.attach(0));
        GLint lp = qPres.loc("uPressure");
        int iters = std::max(1, cfg.integer("pressure_iterations", 20));
        for (int i = 0; i < iters; ++i) {
            G.Uniform1i(lp, prs.read->attach(1));
            blit(prs.write); prs.swap();
        }

        auto& qGrad = pGrad.bind();
        set_mon(qGrad);
        G.Uniform2f(qGrad.loc("texelSize"), vel.tsx, vel.tsy);
        G.Uniform1i(qGrad.loc("uPressure"), prs.read->attach(0));
        G.Uniform1i(qGrad.loc("uVelocity"), vel.read->attach(1));
        blit(vel.write); vel.swap();

        auto& qAdv = pAdvect.bind();
        set_mon(qAdv);
        G.Uniform2f(qAdv.loc("texelSize"), vel.tsx, vel.tsy);
        int u = vel.read->attach(0);
        G.Uniform1i(qAdv.loc("uVelocity"), u);
        G.Uniform1i(qAdv.loc("uSource"), u);
        G.Uniform1f(qAdv.loc("dt"), dt);
        G.Uniform1f(qAdv.loc("dissipation"), (float)c.num("velocity_dissipation", 1.2));
        blit(vel.write); vel.swap();

        G.Uniform1i(qAdv.loc("uVelocity"), vel.read->attach(0));
        G.Uniform1i(qAdv.loc("uSource"), dye.read->attach(1));
        G.Uniform1f(qAdv.loc("dissipation"), (float)c.num("dye_dissipation", 4.0));
        blit(dye.write); dye.swap();
    }

    void step_water(const JVal& c) {
        auto& q = pWave.bind();
        set_mon(q);
        G.Uniform2f(q.loc("texelSize"), wave.tsx, wave.tsy);
        G.Uniform1f(q.loc("damping"), (float)c.num("wave_damping", 0.985));
        int steps = std::max(1, c.integer("wave_speed", 2));
        for (int i = 0; i < steps; ++i) {
            G.Uniform1i(q.loc("uWave"), wave.read->attach(0));
            blit(wave.write); wave.swap();
        }
    }

    void step(float dt) {
        const JVal& c = *cfg.get("params");
        glDisable(GL_BLEND);
        rings.update(ParticleSystem::RING, dt, c);
        if (lastClickKind >= 0 && !clickFx.ps.empty()) {
            JVal cp = c;
            if (lastClickKind == ParticleSystem::SPARKLES) cp["gravity"] = 240.0;
            else if (lastClickKind == ParticleSystem::HEARTS) cp["gravity"] = -80.0;
            clickFx.update(lastClickKind, dt, cp, cx * W, (1.f - cy) * H);
        }
        int mode = c.integer("mode", 0);
        if (is_particle_mode(mode)) parts.update(particle_kind_of(mode), dt, c, cx * W, (1.f - cy) * H);
        else if (is_water_mode(mode)) step_water(c);
        else step_fluid(c, dt);

        if (auto* ex = cfg.get("extra_layers"); ex && ex->isArr()) {
            for (size_t i = 0; i < ex->a.size() && i < 2; ++i) {
                if (auto* ep = ex->a[i].get("params")) {
                    int em = ep->integer("mode", 0);
                    if (em != lastExtraMode[i]) { extraParts[i].clear(); lastExtraMode[i] = em; }
                    if (is_particle_mode(em)) extraParts[i].update(particle_kind_of(em), dt, *ep, cx * W, (1.f - cy) * H);
                    else if (is_water_mode(em) && !is_water_mode(mode)) step_water(*ep);
                }
            }
        }
    }

    void draw_field_layer(const JVal& c, bool blendOn) {
        int mode = c.integer("mode", 0);
        DoubleTarget& src = is_water_mode(mode) ? wave : dye;
        auto& q = pDisp.bind();
        G.Uniform2f(q.loc("texelSize"), 1.5f * src.tsx, 1.5f * src.tsy);
        G.Uniform1i(q.loc("uTexture"), src.read->attach(0));
        G.Uniform1i(q.loc("uMode"), mode);
        G.Uniform1f(q.loc("uBright"), (float)c.num("brightness", 1.0));
        auto [c1, c2] = colors_for_params(c);
        std::string cm = c.get("colors")->str("mode", "rainbow");
        int layers = (cm == "layers2") ? 2 : (cm == "layers3" ? 3 : 0);
        if (layers || (cm == "gradient" && (mode == 2 || mode >= 21))) {
            c1 = hex_rgb(c.get("colors")->str("c1", "#ffffff"));
            c2 = hex_rgb(c.get("colors")->str("c2", "#ffffff"));
        }
        auto c3 = hex_rgb(c.get("colors")->str("c3", "#ffffff"));
        G.Uniform3f(q.loc("uC1"), c1[0], c1[1], c1[2]);
        G.Uniform3f(q.loc("uC2"), c2[0], c2[1], c2[2]);
        G.Uniform3f(q.loc("uC3"), c3[0], c3[1], c3[2]);
        G.Uniform1i(q.loc("uLayers"), layers);
        float maxc1 = std::max({c1[0], c1[1], c1[2]});
        G.Uniform1f(q.loc("uVal"), cm == "rainbow" ? 1.0f : std::max(maxc1, 0.02f));
        G.Uniform1i(q.loc("uRainbow"), cm == "rainbow" ? 1 : 0);
        if (blendOn) { glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); }
        else glDisable(GL_BLEND);
        blit(nullptr);
        if (blendOn) glDisable(GL_BLEND);
    }

    void render() {
        const JVal& c = *cfg.get("params");
        int mode = c.integer("mode", 0);
        if (is_particle_mode(mode)) {
            clear_screen();
            glViewport(0, 0, W, H);
            parts.draw(particle_kind_of(mode), W, H, c, hex_rgb(c.get("colors")->str("c2", "#ffffff")));
        } else {
            draw_field_layer(c, false);
        }
        if (auto* ex = cfg.get("extra_layers"); ex && ex->isArr()) {
            for (size_t i = 0; i < ex->a.size() && i < 2; ++i) {
                if (auto* ep = ex->a[i].get("params")) {
                    int em = ep->integer("mode", 0);
                    if (is_particle_mode(em)) {
                        glViewport(0, 0, W, H);
                        extraParts[i].draw(particle_kind_of(em), W, H, *ep, hex_rgb(ep->get("colors")->str("c2", "#ffffff")));
                    } else if (is_water_mode(em) && !is_water_mode(mode)) {
                        draw_field_layer(*ep, true);
                    }
                }
            }
        }
        glViewport(0, 0, W, H);
        rings.draw(ParticleSystem::RING, W, H, c, {1.f, 1.f, 1.f});
        if (lastClickKind >= 0 && !clickFx.ps.empty()) {
            clickFx.draw(lastClickKind, W, H, c, {1.f, 1.f, 1.f});
        }
    }

    void reload_cfg() {
        std::error_code ec;
        auto mt = fs::last_write_time(PATHS.cfg_path, ec);
        if (ec) return;
        if (has_mtime && mt == cfg_mtime) return;
        cfg_mtime = mt; has_mtime = true;
        JVal nc = read_cfg_file();
        if (nc.str("screens", "all") != cfg.str("screens", "all")) restart = true;
        int oldMode = cfg.get("params")->integer("mode", 0);
        cfg = std::move(nc);
        make_targets();
        if (cfg.get("params")->integer("mode", 0) != oldMode) reset_sim();
    }

    bool init(HINSTANCE hInst, bool thumbMode = false) {
        cfg = read_cfg_file();
        std::error_code ec;
        cfg_mtime = fs::last_write_time(PATHS.cfg_path, ec);
        has_mtime = !ec;

        if (thumbMode) {
            mons = {{0, 0, 900, 600, true}};
            ox = 0; oy = 0; W = 900; H = 600; refW = 1920; refH = 1080;
            mon_uv = {0.f, 0.f, 1.f, 1.f};
            cfg["dye_resolution"] = 1024;
            cfg["sim_resolution"] = 128;
            cfg["keep_on_monitor"] = false;
        } else {
            auto allMons = enum_monitors();
            if (cfg.str("screens", "all") == "primary") {
                for (auto& m : allMons) if (m.primary) mons.push_back(m);
                if (mons.empty()) mons.push_back(allMons[0]);
            } else {
                mons = allMons;
            }
            ox = mons[0].l; oy = mons[0].t;
            int mr = mons[0].r, mb = mons[0].b;
            for (auto& m : mons) {
                ox = std::min(ox, m.l); oy = std::min(oy, m.t);
                mr = std::max(mr, m.r); mb = std::max(mb, m.b);
                if (m.primary) { refW = m.r - m.l; refH = m.b - m.t; }
            }
            W = mr - ox;
            H = (mb - oy) + 1;
            mon_uv.clear();
            for (size_t i = 0; i < mons.size() && i < 6; ++i) {
                auto& m = mons[i];
                mon_uv.push_back((float)(m.l - ox) / W);
                mon_uv.push_back(1.0f - (float)(m.b - oy) / H);
                mon_uv.push_back((float)(m.r - ox) / W);
                mon_uv.push_back(1.0f - (float)(m.t - oy) / H);
            }
        }

        WNDCLASSW wc{};
        wc.style = CS_OWNDC;
        wc.lpfnWndProc = OverlayWndProc;
        wc.hInstance = hInst;
        wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APPICON));
        wc.lpszClassName = L"FluidCursorOverlayWnd";
        RegisterClassW(&wc);

        // Create window WITHOUT WS_EX_LAYERED first so NVIDIA/WDDM gives full hardware-accelerated OpenGL!
        DWORD exStyleInit = WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST;
        hwnd = CreateWindowExW(exStyleInit, L"FluidCursorOverlayWnd", L"Fluid Cursor", WS_POPUP,
                               ox, oy, W, H, nullptr, nullptr, hInst, nullptr);
        if (!hwnd) return false;

        hdc = GetDC(hwnd);
        int pfAttribs[] = {
            WGL_DRAW_TO_WINDOW_ARB, GL_TRUE,
            WGL_SUPPORT_OPENGL_ARB, GL_TRUE,
            WGL_DOUBLE_BUFFER_ARB,  GL_TRUE,
            WGL_PIXEL_TYPE_ARB,     WGL_TYPE_RGBA_ARB,
            WGL_COLOR_BITS_ARB,     32,
            WGL_RED_BITS_ARB,       8,
            WGL_GREEN_BITS_ARB,     8,
            WGL_BLUE_BITS_ARB,      8,
            WGL_ALPHA_BITS_ARB,     8,
            WGL_DEPTH_BITS_ARB,     0,
            WGL_STENCIL_BITS_ARB,   0,
            0
        };
        int pf = 0; UINT num = 0;
        if (!G.wglChoosePixelFormatARB(hdc, pfAttribs, nullptr, 1, &pf, &num) || num == 0) return false;
        PIXELFORMATDESCRIPTOR pfd{};
        DescribePixelFormat(hdc, pf, sizeof(pfd), &pfd);
        SetPixelFormat(hdc, pf, &pfd);

        int ctxAttribs[] = {
            WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
            WGL_CONTEXT_MINOR_VERSION_ARB, 3,
            WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
            0
        };
        hglrc = G.wglCreateContextAttribsARB(hdc, nullptr, ctxAttribs);
        if (!hglrc) return false;
        wglMakeCurrent(hdc, hglrc);
        if (!G.loadGL()) return false;
        if (G.wglSwapIntervalEXT) G.wglSwapIntervalEXT(0);
        {
            const char* ren = (const char*)glGetString(GL_RENDERER);
            const char* ver = (const char*)glGetString(GL_VERSION);
            std::ofstream dl(PATHS.data_dir / L"diag.log");
            if (dl) dl << "Renderer: " << (ren ? ren : "?") << "\nVersion: " << (ver ? ver : "?") << "\nSize: " << W << "x" << H << "\n";
        }

        // Now apply WS_EX_LAYERED + WS_EX_TRANSPARENT + DWM alpha frame (same order as GLFW -> full 60+ FPS GPU!)
        LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        ex = (ex | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOPMOST) & ~WS_EX_APPWINDOW;
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
        SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
        MARGINS margins = {-1, -1, -1, -1};
        DwmExtendFrameIntoClientArea(hwnd, &margins);

        // Compile shaders
        std::string vfull = std::string(SHADER_V_HDR) + SHADER_VERT;
        const char* vp = vfull.c_str();
        GLuint vs = G.CreateShader(GL_VERTEX_SHADER);
        G.ShaderSource(vs, 1, &vp, nullptr);
        G.CompileShader(vs);

        std::string mon = SHADER_MON_GLSL;
        pSplat.create(vs, mon + SHADER_SPLAT);
        pAdvect.create(vs, mon + SHADER_ADVECT);
        pDiv.create(vs, mon + SHADER_DIVERGENCE);
        pCurl.create(vs, SHADER_CURL);
        pVort.create(vs, SHADER_VORTICITY);
        pGrav.create(vs, SHADER_GRAVITY);
        pPres.create(vs, mon + SHADER_PRESSURE);
        pGrad.create(vs, mon + SHADER_GRADSUB);
        pScale.create(vs, SHADER_SCALE);
        pDisp.create(vs, SHADER_DISPLAY);
        pWave.create(vs, mon + SHADER_WAVE);
        pDrop.create(vs, mon + SHADER_DROP);
        G.DeleteShader(vs);

        G.GenVertexArrays(1, &vao);
        G.BindVertexArray(vao);
        float verts[8] = {-1,-1, -1,1, 1,1, 1,-1};
        unsigned short idx[6] = {0,1,2, 0,2,3};
        G.GenBuffers(1, &vb); G.BindBuffer(GL_ARRAY_BUFFER, vb);
        G.BufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
        G.GenBuffers(1, &ib); G.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib);
        G.BufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);
        G.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
        G.EnableVertexAttribArray(0);
        glDisable(GL_BLEND);

        make_targets();
        parts.init(); rings.init(); clickFx.init(); extraParts[0].init(); extraParts[1].init();
        for (auto& m : mons) {
            MonRectF rf{(float)(m.l - ox), (float)(m.t - oy), (float)(m.r - ox), (float)(m.b - oy)};
            parts.bounds.push_back(rf);
            rings.bounds.push_back(rf);
            clickFx.bounds.push_back(rf);
            extraParts[0].bounds.push_back(rf);
            extraParts[1].bounds.push_back(rf);
        }
        G.BindVertexArray(vao);

        if (!thumbMode) {
            // Register hotkeys & System Tray icon
            RegisterHotKey(hwnd, HK_TOGGLE,   MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'F');
            RegisterHotKey(hwnd, HK_SETTINGS, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'S');
            RegisterHotKey(hwnd, HK_QUIT,     MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'Q');

            G_NID.cbSize = sizeof(G_NID);
            G_NID.hWnd = hwnd;
            G_NID.uID = 1;
            G_NID.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
            G_NID.uCallbackMessage = WM_TRAYICON;
            G_NID.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APPICON));
            wcscpy_s(G_NID.szTip, L"Fluid Cursor (Right-click for menu)");
            G_TRAY_ADDED = Shell_NotifyIconW(NIM_ADD, &G_NID) == TRUE;
            G_WM_TASKBAR_CREATED = RegisterWindowMessageW(L"TaskbarCreated");
            WTSRegisterSessionNotification(hwnd, NOTIFY_FOR_THIS_SESSION);
        }

        t0 = std::chrono::steady_clock::now();
        return true;
    }

    void render_thumbs(const std::vector<std::string>& keys) {
        std::vector<unsigned char> rgba(W * H * 4);
        std::vector<unsigned char> rgb(W * H * 3);
        fs::path outDir = PATHS.res_dir / L"thumbs";
        std::error_code ec; fs::create_directories(outDir, ec);
        cfg["extra_layers"] = JVal::arr();
        cfg["click_effect"] = "none";
        int ki = 0;
        for (const auto& k : keys) {
            if (!get_presets_json().has(k)) continue;
            cfg["preset"] = k;
            cfg["params"] = *get_presets_json().get(k);
            reset_sim();
            inited = false; emit_carry = 0.0;
            bool isPart = is_particle_mode(cfg["params"].integer("mode", 0));
            int frames = isPart ? 105 : 150;
            double seed = (ki + 1) * 1.37;
            for (int f = 0; f < frames; ++f) {
                double u = (double)f / (double)(frames - 1);
                double ang = u * 6.28318530718;
                float nx, ny;
                if (isPart) {
                    // Figure-8 infinity loop (matches Claude's particle thumbs!)
                    nx = 0.5f + 0.36f * (float)std::sin(ang + seed * 0.25);
                    ny = 0.5f + 0.28f * (float)std::sin(ang * 2.0 + seed * 0.15);
                } else {
                    // Unique multi-stroke swirling turbulence per fluid preset!
                    int style = ki % 5;
                    if (style == 0) { // mercury: double lissajous swirl
                        nx = 0.5f + 0.38f * (float)std::sin(ang * 1.5 + 0.4);
                        ny = 0.5f + 0.35f * (float)std::cos(ang * 2.5 + 0.2);
                    } else if (style == 1) { // gold: ascending twin ribbons
                        nx = 0.5f + 0.40f * (float)std::cos(ang * 2.0 - 0.7);
                        ny = 0.18f + 0.68f * (float)u + 0.14f * (float)std::sin(ang * 3.0);
                    } else if (style == 2) { // frost: wide sweeping diagonal mist
                        nx = 0.12f + 0.76f * (float)std::fmod(u * 1.8, 1.0);
                        ny = 0.5f + 0.36f * (float)std::sin(ang * 2.0 + 1.1);
                    } else if (style == 3) { // oilslick: tight vortex spiral
                        float rad = 0.08f + 0.36f * (float)std::sin(u * 3.14159);
                        nx = 0.5f + rad * (float)std::cos(ang * 3.2);
                        ny = 0.5f + rad * (float)std::sin(ang * 3.2);
                    } else { // void: colliding counter-arcs
                        nx = 0.5f + 0.38f * (float)std::sin(ang * 2.2 + 1.8);
                        ny = 0.5f + 0.34f * (float)std::sin(ang * 1.3 - 0.6);
                    }
                    if (f == 40 || f == 95) {
                        cx = nx; cy = ny; burst();
                    }
                }
                if (!inited) { cx = px = nx; cy = py = ny; inited = true; }
                else { cx = nx; cy = ny; move_splats(); }
                step(1.0f / 60.0f);
            }
            ++ki;
            render();
            glFinish();
            glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
            for (int y = 0; y < H; ++y) {
                int sy = H - 1 - y;
                for (int x = 0; x < W; ++x) {
                    const unsigned char* s = &rgba[(sy * W + x) * 4];
                    unsigned char* d = &rgb[(y * W + x) * 3];
                    float a = s[3] / 255.0f;
                    // Composite premultiplied output onto dark card background (#0d0e16)
                    d[0] = (unsigned char)std::clamp<int>((int)(s[0] + 13 * (1.0f - a)), 0, 255);
                    d[1] = (unsigned char)std::clamp<int>((int)(s[1] + 14 * (1.0f - a)), 0, 255);
                    d[2] = (unsigned char)std::clamp<int>((int)(s[2] + 22 * (1.0f - a)), 0, 255);
                }
            }
            std::ofstream out(outDir / (k + ".ppm"), std::ios::binary);
            if (out) {
                out << "P6\n" << W << " " << H << "\n255\n";
                out.write((const char*)rgb.data(), (std::streamsize)rgb.size());
            }
        }
    }

    void cleanup() {
        // Make sure memory is cleanly freed on restart/exit (zero GPU leaks)
        dye.dispose(); vel.dispose(); divT.dispose(); curlT.dispose(); prs.dispose(); wave.dispose();
        if (G_TRAY_ADDED) { Shell_NotifyIconW(NIM_DELETE, &G_NID); G_TRAY_ADDED = false; }
        if (hwnd) {
            WTSUnRegisterSessionNotification(hwnd);
            UnregisterHotKey(hwnd, HK_TOGGLE);
            UnregisterHotKey(hwnd, HK_SETTINGS);
            UnregisterHotKey(hwnd, HK_QUIT);
        }
        if (hglrc) { wglMakeCurrent(nullptr, nullptr); wglDeleteContext(hglrc); hglrc = nullptr; }
        if (hdc && hwnd) { ReleaseDC(hwnd, hdc); hdc = nullptr; }
        if (hwnd) { DestroyWindow(hwnd); hwnd = nullptr; }
    }

    bool run() {
        bool visible = false, running = false;
        double last_move = elapsed(), last_frame = last_move, next_check = 0.0;
        POINT last_pos{}; GetCursorPos(&last_pos);
        bool was_click = false;
        bool has_fs = false;
        RECT fs_rect{};

        while (!G_QUIT.load() && !restart) {
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) { G_QUIT.store(true); break; }
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            if (G_QUIT.load()) break;
            if (G_SESSION_LOCKED.load()) {
                if (visible) { ShowWindow(hwnd, SW_HIDE); visible = false; }
                running = false;
                Sleep(100);
                continue;
            }
            if (G_DISPLAY_CHANGED.exchange(false)) {
                Sleep(450); // let multi-monitor hotplug settle before recreating WGL context
                restart = true;
                break;
            }
            if (G_OPEN_SETTINGS.exchange(false)) {
                std::thread([]() { open_settings_window(); }).detach();
            }

            double now = elapsed();
            if (now >= next_check) {
                next_check = now + 0.5;
                if (cfg.str("screens", "all") != "primary") {
                    int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
                    int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
                    if (vw > 0 && vh > 0 && (vw != W || (vh + 1) != H)) {
                        restart = true;
                        break;
                    }
                }
                reload_cfg();
                std::error_code ec;
                if (fs::exists(PATHS.quit_flag, ec)) {
                    fs::remove(PATHS.quit_flag, ec);
                    G_QUIT.store(true);
                    break;
                }
                has_fs = cfg.boolean("pause_on_fullscreen", true) && fullscreen_app_rect(hwnd, fs_rect);
                if (visible) {
                    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
                }
            }

            POINT pos{}; GetCursorPos(&pos);
            bool on_fs = has_fs && pos.x >= fs_rect.left && pos.x < fs_rect.right && pos.y >= fs_rect.top && pos.y < fs_rect.bottom;
            bool enabled = G_ENABLED.load();
            bool active = enabled && !on_fs;
            bool click = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
            bool did_move = (pos.x != last_pos.x || pos.y != last_pos.y);

            if (active && (did_move || (click && !was_click))) {
                for (size_t i = 0; i < mons.size(); ++i) {
                    auto& m = mons[i];
                    if (pos.x >= m.l && pos.x < m.r && pos.y >= m.t && pos.y < m.b) {
                        refW = m.r - m.l; refH = m.b - m.t;
                        parts.mon = (int)i; rings.mon = (int)i; clickFx.mon = (int)i;
                        extraParts[0].mon = (int)i; extraParts[1].mon = (int)i;
                        break;
                    }
                }
                bool clip = cfg.boolean("keep_on_monitor", true);
                parts.clip = clip; rings.clip = clip; clickFx.clip = clip;
                extraParts[0].clip = clip; extraParts[1].clip = clip;
                float nx = (float)(pos.x - ox) / (float)W;
                float ny = 1.0f - (float)(pos.y - oy) / (float)H;
                if (!inited) { cx = px = nx; cy = py = ny; inited = true; }
                else { cx = nx; cy = ny; moved = true; }
                last_move = now;
                if (!running) {
                    running = true; last_frame = now;
                    if (!visible) {
                        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
                        SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_ASYNCWINDOWPOS);
                        visible = true;
                    }
                }
                if (click && !was_click && (cfg.boolean("click_burst", true) || cfg.boolean("click_ring", true))) {
                    burst();
                }
            }
            last_pos = pos; was_click = click;

            if (running && (!enabled || now - last_move > cfg.num("idle_stop_seconds", 10.0))) {
                running = false;
                reset_sim();
                inited = false;
                clear_screen();
                SwapBuffers(hdc);
            }
            if (visible && !running && (!enabled || has_fs || now - last_move > cfg.num("hide_after_seconds", 120.0))) {
                ShowWindow(hwnd, SW_HIDE);
                visible = false;
            }

            if (!running) { Sleep(16); continue; }
            float dt = (float)std::min(now - last_frame, 1.0 / 60.0);
            last_frame = now;
            if (moved) { moved = false; move_splats(); }
            step(dt);
            render();
            SwapBuffers(hdc);
            // Rock-solid 60.0 FPS pacing on every monitor (60/75/120/144/165 Hz), no DwmFlush 33ms hitches
            double target = now + (1.0 / 60.0);
            double rem = target - elapsed();
            if (rem > 0.002) Sleep((DWORD)((rem - 0.0015) * 1000.0));
            while (elapsed() < target) { SwitchToThread(); }
        }
        return restart;
    }
};

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR cmdLine, int) {
    // Per-monitor DPI awareness
    HMODULE shcore = LoadLibraryW(L"shcore.dll");
    if (shcore) {
        typedef HRESULT (WINAPI *PFN)(int);
        auto fn = (PFN)GetProcAddress(shcore, "SetProcessDpiAwareness");
        if (fn) fn(2);
    } else {
        SetProcessDPIAware();
    }

    PATHS.init();
    WSADATA wsa{}; WSAStartup(MAKEWORD(2, 2), &wsa);

    std::wstring args = cmdLine ? cmdLine : L"";
    bool wantSettings = args.find(L"--settings") != std::wstring::npos;
    bool wantQuit = args.find(L"--quit") != std::wstring::npos;

    if (args.find(L"--render-thumbs") != std::wstring::npos) {
        if (init_wgl_extensions(hInst)) {
            FluidApp app;
            if (app.init(hInst, true)) {
                app.render_thumbs({"mercury","gold","frost","oilslick","void","butterflies","prism","feathers","arcane","halo"});
                app.cleanup();
            }
        }
        WSACleanup();
        return 0;
    }

    if (wantQuit) {
        std::ofstream f(PATHS.quit_flag);
        WSACleanup();
        return 0;
    }

    if (wantSettings) {
        if (is_ui_server_up()) {
            open_settings_window();
            WSACleanup();
            return 0;
        }
        // Start main overlay first, wait up to 5s, then open settings
        wchar_t exe[MAX_PATH]{}; GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring cmd = std::wstring(L"\"") + exe + L"\"";
        STARTUPINFOW si{}; si.cb = sizeof(si); PROCESS_INFORMATION pi{};
        if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
        }
        for (int i = 0; i < 20; ++i) {
            Sleep(250);
            if (is_ui_server_up()) break;
        }
        open_settings_window();
        WSACleanup();
        return 0;
    }

    // Clear stale .quit flag on fresh launch
    { std::error_code ec; fs::remove(PATHS.quit_flag, ec); }

    HANDLE mtx = CreateMutexW(nullptr, FALSE, L"FluidCursorNative");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (mtx) CloseHandle(mtx);
        WSACleanup();
        return 0;
    }

    timeBeginPeriod(1);
    if (!init_wgl_extensions(hInst)) {
        timeEndPeriod(1);
        if (mtx) CloseHandle(mtx);
        WSACleanup();
        return 1;
    }

    start_http_server_thread();

    bool doRestart = false;
    do {
        FluidApp app;
        if (!app.init(hInst)) break;
        doRestart = app.run();
        app.cleanup();
    } while (doRestart && !G_QUIT.load());

    G_STOP_SERVER.store(true);
    timeEndPeriod(1);
    if (mtx) CloseHandle(mtx);
    WSACleanup();
    return 0;
}
