# CrummyHunt (`crummium_wpe`)

**CrummyHunt** is an extremely lightweight C++17 web browser for Linux that embeds the **WPE WebKit** engine (`libwpewebkit` + `WPEBackend-fdo`) inside a minimalist **FLTK** (`Fl_Double_Window` + `Fl_Gl_Window`) desktop window—with zero GTK, GDK, or Wayland-specific UI toolkit dependencies.

## Project Goal

Modern websites increasingly rely on full HTML5, CSS, and JavaScript engines, which leaves users on low-RAM single-board computers (SBCs), older laptops, and minimal Linux desktops stuck choosing between text-only browsers that break modern sites or heavyweight desktop browsers that consume 500 MB–1.5 GB+ of RAM.

**CrummyHunt** bridges that gap:
- **Modern web compatibility when you need it:** Uses WPE WebKit—the embedded WebKit port designed for constrained hardware—so modern web apps, logins, documentation, and HTTPS sites still render and work.
- **Minimalist FLTK UI shell:** A flat, fast top toolbar (`<`, `>`, `R`, URL bar) and a thin 2px load-progress bar built directly with FLTK 1.3/1.4, keeping the UI process tiny (~12–22 MB RSS).
- **Aggressive low-RAM tuning by default:** Disables in-memory page caching (`WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER`), runs ephemerally by default, forces a single shared web process / single-view policy, caps WebProcess memory via `WebKitMemoryPressureSettings` (default 192 MB, configurable with `--mem-limit-mb`), and turns off heavy subsystems (WebGL, WebAudio, MediaStream, MediaSource, Smooth Scrolling, Developer Extras, and GPU layer acceleration).
- **Display-server agnostic (X11/XLibre & Wayland):** Uses zero-copy `EGLImage` compositing when FLTK runs on an EGL context (Wayland / FLTK 1.4) and automatically falls back to `WPEBackend-fdo` SHM buffers uploaded via `glTexSubImage2D` on classic X11 / XLibre GLX contexts.

## Installing Prerequisites

### Debian 13 (Trixie) — ARM64 & x86_64
Debian Trixie ships `libwpewebkit-2.0-dev` and `libfltk1.4-dev` (with native Wayland + X11 support in FLTK):
```bash
sudo apt update && sudo apt install -y \
  build-essential cmake pkg-config \
  libfltk1.4-dev libwpewebkit-2.0-dev \
  libwpe-1.0-dev libwpebackend-fdo-1.0-dev \
  libegl-dev libgles2-mesa-dev libgl-dev \
  libglib2.0-dev libxkbcommon-dev libwayland-dev
```
*(If you prefer FLTK 1.3 on Trixie, substitute `libfltk1.3-dev` for `libfltk1.4-dev`.)*

### Ubuntu 24.04 LTS (Noble Numbat) — ARM64 & x86_64
```bash
sudo apt update && sudo apt install -y \
  build-essential cmake pkg-config \
  libfltk1.3-dev libwpewebkit-2.0-dev \
  libwpe-1.0-dev libwpebackend-fdo-1.0-dev \
  libegl-dev libgles2-mesa-dev libgl-dev \
  libglib2.0-dev libxkbcommon-dev libwayland-dev
```

### Debian 12 (Bookworm) & Ubuntu 22.04 LTS (Jammy) — ARM64 & x86_64
Bookworm and Jammy ship WPE WebKit 1.1 (`CMakeLists.txt` detects this automatically and sets `CRUMMY_WPE_API_1=1`):
```bash
sudo apt update && sudo apt install -y \
  build-essential cmake pkg-config \
  libfltk1.3-dev libwpewebkit-1.1-dev \
  libwpe-1.0-dev libwpebackend-fdo-1.0-dev \
  libegl-dev libgles2-mesa-dev libgl-dev \
  libglib2.0-dev libxkbcommon-dev libwayland-dev
```

### Armbian (Bookworm / Noble / Trixie on RK3588, Allwinner, Raspberry Pi, etc.)
Use the helper script to automatically pick `libwpewebkit-2.0-dev` or `libwpewebkit-1.1-dev` and `libfltk1.4-dev` or `libfltk1.3-dev`, install dependencies, and compile in one step:
```bash
chmod +x scripts/install_deps.sh
./scripts/install_deps.sh
```

## Building from Source

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
```

Optional system-wide installation (`/usr/local/bin/crummium_wpe`):
```bash
sudo cmake --install build
```

## Running CrummyHunt

```bash
# Default ephemeral low-RAM launch
./build/crummium_wpe https://lite.duckduckgo.com/lite/

# Strictest low-RAM profile for 512MB–1GB SBCs
./build/crummium_wpe --no-compositing --mem-limit-mb 128 https://news.ycombinator.com

# Explicit SHM buffer export for X11/XLibre GLX or minimal SBC GPU drivers
./build/crummium_wpe --shm-only --width 1024 --height 600 https://example.org
```

### On-Demand Media/Heavy Mode & RAM Warning Guard
- **Zero overhead at startup:** MediaSource (MSE), WebAudio, WebGL, MediaStream, and GPU hardware acceleration stay **OFF** when CrummyHunt starts.
- **Toolbar `Media: OFF` / `Media: ON` button:** Click anytime (for example, on YouTube or heavy interactive apps) to dynamically enable those flags without restarting the browser, raise the memory pressure cap, silence RAM warnings, and reload the current page. Click again to drop back to strict low-RAM defaults.
- **Live 188 MB / +25 MB RSS warning monitor:** While `Media: OFF` is active, CrummyHunt samples live Linux `/proc` RSS across its UI and WPE child processes every 1.5 seconds. If scrolling a heavy JS feed (such as Facebook) pushes total RSS to **188 MB**, an inline non-blocking warning bar appears—and re-warns every **+25 MB** (`213 MB`, `238 MB`, `263 MB`, ...) unless you enlarge the cap (via the toolbar `Cap:` field or `+50 MB Cap` button) or press `Media: ON`.

### CLI Options
| Flag | Description |
| --- | --- |
| `--no-compositing` | Sets `WEBKIT_DISABLE_COMPOSITING_MODE=1` before WebKit initializes. |
| `--shm-only` | Forces WPE FDO SHM buffer export and sets `WEBKIT_DISABLE_DMABUF_RENDERER=1`. |
| `--persistent` | Disables default ephemeral mode to persist website storage. |
| `--warn-mb <N>` | Initial RSS warning threshold in MB while Media is OFF; repeats every `+25 MB` (default `188`). |
| `--mem-limit-mb <N>` | Hard `WebKitWebProcess` memory pressure cap in MB (default `384`). |
| `--width <N>` / `--height <N>` | Sets initial window dimensions (default `1024x720`). |
| `-h`, `--help` | Prints usage summary. |

### Expected RAM Footprint
- **Lightweight / text-oriented sites:** ~75–130 MB total RSS across UI, network, and web processes.
- **Heavier modern JavaScript sites:** ~150–240 MB total RSS (bounded by `--mem-limit-mb`).
- **Clean exit:** Closing the window or sending `SIGINT`/`SIGTERM` explicitly terminates `WebKitWebProcess` and drains GLib teardown events so no background processes are left behind.

### Keyboard Shortcuts
- `Ctrl+L` — Focus and select URL bar
- `Ctrl+R` / `F5` — Reload or stop current load
- `Alt+Left` / `Alt+Right` — Back / Forward
- `Ctrl+Q` — Clean shutdown and quit

## License & Credits

**CrummyHunt (`crummium_wpe`)** is free software licensed under the **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)**.

Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

See the [`LICENSE`](LICENSE) file for license terms and how to obtain the full GPL-3.0 text.
