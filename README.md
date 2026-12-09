# Fluid Cursor

**A 1.97 MB native C++20 + OpenGL 3.3 Windows desktop cursor overlay — 38 real-time GPU effects, Mix Mode (up to 3 simultaneous layers), 6 curated Combos, 4 Click Effects, locked 60.0 FPS, 100% offline, zero telemetry.**

Built by [@ChrisAIcoach](https://x.com/ChrisAIcoach) (ChrisAILabs). Free and open source under the **MIT License**.

[![Build Windows MSI](https://github.com/ChrisAILabs/fluid-cursor/actions/workflows/build-release.yml/badge.svg)](https://github.com/ChrisAILabs/fluid-cursor/actions/workflows/build-release.yml)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%2F%2011%20x64-0078D6?style=flat-square)](#download--install)
[![Engine](https://img.shields.io/badge/Engine-C%2B%2B20%20%2B%20OpenGL%203.3-8b7bff?style=flat-square)](#architecture--build-from-source)
[![Size](https://img.shields.io/badge/MSI%20Installer-1.97%20MB-36d6ff?style=flat-square)](#download--install)
[![License](https://img.shields.io/badge/License-MIT-3ddc97?style=flat-square)](LICENSE)

---

## Visual Preview

![Fluid Cursor Effects Showcase](assets/effects-showcase.png)

---

## Download & Install (Windows 10 / 11 x64)

1. Download **`FluidCursor-Setup-1.1.8.msi`** (`1.97 MB`) from [**GitHub Releases**](https://github.com/ChrisAILabs/fluid-cursor/releases/latest).
2. Double-click to install. It installs per-user into `%LOCALAPPDATA%\Programs\FluidCursor` (no admin elevation required) and adds Start Menu, Desktop Settings, and Windows Startup shortcuts.
   > **Note on Windows SmartScreen:** Because this is a free open-source indie project without a paid EV code-signing certificate, Windows SmartScreen may show *"Windows protected your PC"* on first run. Click **More info → Run anyway** — or inspect every line of C++ in [`src/`](src/) and compile it yourself in 10 seconds below.
3. Launch **Fluid Cursor** from the Start Menu. Press **`Ctrl + Alt + S`** at any time to open the live Settings window.

*(Works on the Windows desktop, multi-monitor setups, screen recordings, OBS/streams, and borderless-windowed games. Exclusive fullscreen games automatically pause the overlay by default.)*

---

## Global Hotkeys & System Tray

| Shortcut / Action | What It Does |
|---|---|
| **`Ctrl + Alt + F`** | Toggle cursor effects On / Off instantly |
| **`Ctrl + Alt + S`** | Open or focus the live Settings window (`127.0.0.1:8841`) |
| **`Ctrl + Alt + Q`** | Quit Fluid Cursor cleanly |
| **System Tray icon** | Left/right-click to toggle effects, open Settings, or Quit (auto-restores if Explorer restarts) |
| **`FluidCursor.exe --settings`** | Launch directly into the Settings window |

---

## Complete Effects Catalog (38 Real-Time GPU Effects)

All 38 effects run natively on your GPU at a locked **60.0 FPS** with real-time parameter updates.

### 1. Navier-Stokes Fluid Shaders (16 Effects)
Real-time 2D incompressible fluid dynamics solved on the GPU (`GLSL 330`).

| # | Effect | Description |
|---|---|---|
| 1 | **Rainbow edges** | Thin smoke whose edges glow in shifting rainbow colours, like a soap film. |
| 2 | **Smoke** | Soft lit smoke that rises gently and curls into whirls. |
| 3 | **Fog** | Wide, slow, pale fog that drifts and spreads smoothly. |
| 4 | **Fire** | Rising flames — dark at the edge, shifting through colour 1 and colour 2 to white-hot in the core. |
| 5 | **Lava** | Heavy, slow molten fire colours that sink downward. |
| 6 | **Neon ink** | Bright, high-contrast glowing ink that swirls sharply behind the cursor. |
| 7 | **Plasma** | Fast, high-curl glowing ink rendered in 3 layered colours. |
| 8 | **Aurora** | Long, soft glowing curtains inspired by the northern lights. |
| 9 | **Toxic** | Rising green-yellow chemical smoke. |
| 10 | **Ghost** | Faint, pale spectral wisps that rise fast and vanish. |
| 11 | **Dark ink** | Deep dark ink clouds — designed for light/white pages. |
| 12 | **Liquid mercury** | Glossy chrome liquid metal with bright specular reflections. |
| 13 | **Molten gold** | Warm liquid gold with rich amber and white highlights. |
| 14 | **Frost mist** | Crystalline icy mist that shimmers along its edges. |
| 15 | **Oil slick holo** | Metallic holographic rainbow sheen. |
| 16 | **Cosmic void** | Dark gravitational core surrounded by a glowing violet-gold rim. |

### 2. Water Wave Simulations (2 Effects)
Real-time 2D wave-equation surface shaders.

| # | Effect | Description |
|---|---|---|
| 17 | **Water ripples** | Delicate concentric rings on a water surface; only the light catching the waves is visible. |
| 18 | **Ocean** | Bigger, longer-travelling deep-blue waves. |

### 3. Native GPU Particle Systems (20 Effects)
Premultiplied-alpha GPU particle engine with per-particle physics, spin, twinkle, and colour blending.

| # | Effect | Description |
|---|---|---|
| 19 | **Sakura petals** | Pink cherry-blossom petals that fall slowly, sway, and turn. |
| 20 | **Autumn leaves** | Orange, red, and green leaves that tumble and drift down. |
| 21 | **Sparkles** | Small 4-point stars that twinkle and fade quickly. |
| 22 | **Stars** | 5-point stars that pulse and twinkle behind your cursor. |
| 23 | **Fireflies** | Warm glowing dots that wander organically and pulse. |
| 24 | **Embers** | Hot rising sparks that flicker like a campfire. |
| 25 | **Snow** | Soft snowflakes that drift down and sway. |
| 26 | **Rain** | Fast, thin falling rain streaks. |
| 27 | **Bubbles** | Iridescent soap bubbles that float upward and pop. |
| 28 | **Hearts** | Floating hearts that rise gently and rock side to side. |
| 29 | **Confetti** | Colourful strips that jump upward, tumble, and fall. |
| 30 | **Pixels** | Retro square pixels trailing behind the cursor. |
| 31 | **Comet trail** | A thin, bright glowing line following mouse movement. |
| 32 | **Galaxy swirl** | Tiny stars orbiting and spiralling around the cursor. |
| 33 | **Lightning** | Short electric bolts crackling out from the cursor. |
| 34 | **Glow butterflies** | Tiny luminous butterflies that flap and flutter away. |
| 35 | **Prism shards** | Faceted glowing crystal diamonds that catch light and spin. |
| 36 | **Floating feathers** | Soft luminous feathers that drift and sway slowly. |
| 37 | **Arcane rings** | Glowing geometric magic seals that rotate and fade. |
| 38 | **Orbiting halo** | Glowing starlets orbiting smoothly around the mouse. |

---

## Mix Mode (Up to 3 Simultaneous Layers) & 6 Curated Combos

You can run any **Base** effect (Fluid, Water, or Particle) and stack up to **2 additional layers** (Particle or Water) on top of it simultaneously at 60 FPS. Click **`+ Mix`** on any effect card to add/remove it, and click the layer pills at the top of the right panel to tune each layer's colours and sliders independently.

### 6 One-Click Curated Combos

| Combo | Base Layer | Extra Layer(s) | Click Effect |
|---|---|---|---|
| **Dragonfire** | Fire | + Embers | Firework |
| **Starlight** | Aurora | + Stars | Ring |
| **Arcane storm** | Cosmic void | + Arcane rings | Lightning |
| **Sakura breeze** | Frost mist | + Sakura petals | Heart pop |
| **Molten halo** | Molten gold | + Orbiting halo | Firework |
| **Prism dream** | Oil slick holo | + Prism shards + Bubbles | Ring |

---

## Complete Settings & Controls Reference

Press **`Ctrl + Alt + S`** to open the local Settings UI (`http://127.0.0.1:8841`). Every adjustment applies **live on screen** with zero restart and auto-saves to `%LOCALAPPDATA%\FluidCursor\config.json`.

### Top Bar & Browsing
- **Category Filter Tabs:** `All`, `Combos`, `Fluid`, `Water`, `Particles`
- **Live Search:** Instant search across all 38 effect names and descriptions
- **Window Theme Switcher:** `Dark` mode and `Girly ♡` pastel pink mode (with matching pink app icon)
- **Master Effect Switch:** One-click `Effect on / off` toggle

### Colour Controls (Per Layer)
- **5 Colour Modes:**
  - `Rainbow` — Continuous shifting rainbow spectrum
  - `1 colour` (`solid`) — Single custom colour
  - `2 colours` (`gradient`) — Smooth oscillation between Colour 1 and Colour 2
  - `Edge + core` (`layers2`) — Outer edge colour + inner core colour (particles blend both)
  - `Edge + mid + core` (`layers3`) — 3-band depth colouring (edge, middle, core)
- **3 Live Colour Pickers:** Colour 1 (Edge), Colour 2 (Middle/Core), Colour 3 (Core)
- **Colour Speed Slider:** Controls how fast `Rainbow` or `2 colours` cycles
- **Quick Actions:** **`Surprise colours`** (instant random palette) and **`Reset layer`** (restore preset defaults)

### Look & Motion Sliders (Per Layer)

#### Fluid Sliders (9)
| Slider | Range | What It Controls |
|---|---|---|
| **Amount** | `0.02 – 3.0` | How much fluid/smoke each mouse move adds (higher = thicker) |
| **Brightness** | `0.1 – 3.0` | Visual colour intensity on screen |
| **Fade speed** | `0.1 – 10.0` | How quickly the trail disappears (low = long trail, high = short) |
| **Swirl** (`curl`) | `0.0 – 60.0` | Vorticity confinement — how tightly fluid curls into whirls (`0` = smooth) |
| **Rise / sink** (`gravity`) | `-600 – +600` | Negative rises (like fire/smoke); positive sinks (like lava) |
| **Push** (`force`) | `20 – 1500` | Velocity impulse applied by mouse motion |
| **Brush size** (`dye_radius`) | `0.00005 – 0.02` | Width of the colour ribbon painted by the cursor |
| **Push size** (`splat_radius`) | `0.0002 – 0.03` | Radius of the velocity push around the cursor |
| **Calm down** (`velocity_dissipation`) | `0.05 – 5.0` | How quickly fluid motion settles to rest |

#### Particle Sliders (9)
| Slider | Range | What It Controls |
|---|---|---|
| **Amount** | `0.1 – 6.0` | Multiplier for how many particles spawn |
| **Size** | `3 – 60 px` | Particle size in pixels (bolt length for Lightning) |
| **Life** | `0.2 – 12.0 s` | Seconds before each particle fades away |
| **Fall / rise** (`gravity`) | `-600 – +900` | Negative rises; positive falls |
| **Spin** | `0.0 – 8.0` | Rotation speed (swirl speed for Galaxy) |
| **Twinkle** | `1.0 – 40.0` | Blink / pulse frequency (Sparkles, Stars, Fireflies, Galaxy) |
| **Rate** | `0.002 – 1.0` | Spawn density per pixel of cursor movement |
| **Line width** | `1.0 – 20.0 px` | Stroke thickness (Lightning and Rain) |
| **Brightness** | `0.1 – 3.0` | Glow / opacity intensity |

#### Water Ripple Sliders (5)
| Slider | Range | What It Controls |
|---|---|---|
| **Amount** | `0.01 – 1.0` | Depth/strength of each cursor drop |
| **Brightness** | `0.1 – 3.0` | Specular highlight strength on the waves |
| **Drop size** | `0.00005 – 0.005` | Radius of each drop impulse |
| **Wave life** (`wave_damping`) | `0.95 – 0.999` | How far waves travel before fading out |
| **Wave speed** | `1 – 6` | Wave propagation speed |

### Click Effects & Behaviour Options
- **5 Click Effects:** `Ring`, `Firework`, `Heart pop`, `Lightning`, `Off`
- **Burst on click (`click_burst`):** Emits a puff of fluid or particles wherever you click
- **Monitor edges are walls (`keep_on_monitor`):** On = fluid bounces off each monitor edge; Off = fluid flows seamlessly across monitors
- **Pause over exclusive-fullscreen games (`pause_on_fullscreen`):** Automatically pauses rendering over exclusive-fullscreen apps while keeping effects active over browsers and videos
- **Smart Idle Power-Saving:** Automatically slows/pauses GPU simulation when your mouse is idle (`idle_stop_seconds: 10`, `hide_after_seconds: 120`) and wakes instantaneously on the next pixel of movement
- **Display & Session Resilience:** Automatically recovers OpenGL context across monitor hotplug (`WM_DISPLAYCHANGE`), Windows sleep/wake (`WM_POWERBROADCAST`), and `Win + L` Lock/Unlock (`WM_WTSSESSION_CHANGE`)

### Advanced JSON Config (`%LOCALAPPDATA%\FluidCursor\config.json`)
Power users can also tweak simulation quality directly in `config.json`:
- `dye_resolution` (default `1024`) — Fluid colour buffer resolution
- `sim_resolution` (default `128`) — Fluid velocity/pressure grid resolution
- `ripple_resolution` (default `512`) — Water wave grid resolution
- `pressure_iterations` (default `20`) — Jacobi pressure solver iterations
- `screens` (default `"all"`) — Monitor coverage

---

## Why It Was Rebuilt From Scratch

The first prototype was built in Python with PyInstaller + Inno Setup. It worked, but it was heavy and triggered antivirus false positives (a well-known issue with unsigned PyInstaller bootloaders).

So the entire app was rewritten in **pure native C++20 + Win32 + OpenGL 3.3** with a clean **WiX 5 `.msi` installer**:
- **Installer size:** `1.97 MB` (`FluidCursor-Setup-1.1.8.msi`)
- **Memory footprint:** `~60–90 MB` active working set across multi-monitor setups (tested at `6400×1441`)
- **Frame rate:** Locked `60.0 FPS` hardware-accelerated OpenGL 3.3 (zero GDI fallback, zero `DwmFlush` hitches)
- **Zero-RPC stability (`v1.1.8`):** Pure Win32 foreground detection with zero `explorer.exe` RPC blocking
- **VirusTotal:** Native WiX 5 MSI architecture tested `0 / 60` clean on initial native build (`v1.0.0`); you can verify any release hash directly on VirusTotal.
- **Privacy:** 100% offline. No internet requests, no analytics, no telemetry. Local settings UI binds strictly to `127.0.0.1:8841`.

![VirusTotal 0/60 Clean Scan](assets/vt-msi-0-60.png)

---

## Architecture & Build From Source

Zero external package managers, zero CMake bloat, zero third-party DLLs. Everything lives in **7 self-contained files** under `src/`:

- [`src/main.cpp`](src/main.cpp) — Win32 multi-monitor click-through overlay, WGL OpenGL 3.3 context, 60.0 FPS spin-wait pacing, hotkeys, system tray, Lock/Unlock & display-change recovery
- [`src/gl_loader.h`](src/gl_loader.h) — Minimal self-contained OpenGL 3.3 Core + WGL loader
- [`src/shaders.h`](src/shaders.h) — GLSL 330 Navier-Stokes fluid solver, water wave solver, and 24 display/particle shaders
- [`src/particles.h`](src/particles.h) — Premultiplied-alpha GPU particle engine (20 particle systems + 4 click effects)
- [`src/presets.h`](src/presets.h) — All 38 presets, 6 curated Combos, slider metadata, and atomic `config.json` persistence
- [`src/http_server.h`](src/http_server.h) — Lightweight localhost-only WinSock2 HTTP server (`127.0.0.1:8841`) serving `dist/ui.html`
- [`src/json_mini.h`](src/json_mini.h) — Tiny zero-dependency JSON parser/serializer

### Prerequisites
- **MinGW-W64 GCC** (C++20, e.g. WinLibs GCC 14+)
- *(Optional)* **WiX Toolset v5** (`dotnet tool install --global wix`) to package the `.msi`

### Compile
```powershell
# Build dist\FluidCursor.exe
.\build.ps1

# Build dist\FluidCursor.exe + release\FluidCursor-Setup-1.1.8.msi
.\build.ps1 -BuildMsi
```

---

## License & Code Signing Policy

[MIT License](LICENSE) — use it, fork it, learn from it, build your own effects.

See [`CODE_SIGNING_POLICY.md`](CODE_SIGNING_POLICY.md) for our build integrity, privacy (100% offline, zero telemetry), and code signing policy.
