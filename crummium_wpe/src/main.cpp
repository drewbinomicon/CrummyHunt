// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#include <csignal>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#include <FL/Fl.H>
#include <glib.h>

#include "browser_window.hpp"
#include "wpe_bridge.hpp"

namespace {

volatile std::sig_atomic_t g_quit_requested = 0;

void handle_posix_signal(int /*sig*/) {
    g_quit_requested = 1;
}

void print_usage(const char* prog) {
    std::cout
        << "CrummyHunt (crummium_wpe) " << CRUMMY_APP_VERSION
        << " - Minimal FLTK + WPE WebKit Browser\n\n"
        << "Usage:\n"
        << "  " << prog << " [options] [url]\n\n"
        << "Options:\n"
        << "  --no-compositing      Set WEBKIT_DISABLE_COMPOSITING_MODE=1 before WebKit init\n"
        << "  --shm-only            Force WPEBackend-fdo SHM buffer export (X11/GLX fallback)\n"
        << "  --persistent          Use persistent WebsiteDataManager instead of ephemeral context\n"
        << "  --mem-limit-mb <N>    WebKitWebProcess memory pressure cap in MB (default: 192)\n"
        << "  --width <N>           Initial window width in pixels (default: 1024)\n"
        << "  --height <N>          Initial window height in pixels (default: 720)\n"
        << "  -h, --help            Show this help message\n";
}

// Pumps pending GLib main context events without blocking the FLTK UI loop.
void glib_pump_timeout(void* data) {
    auto* window = static_cast<crummy::BrowserWindow*>(data);

    if (g_quit_requested) {
        if (window) {
            window->shutdown_and_close();
        }
        return;
    }

    constexpr int kMaxEventsPerTick = 64;
    int processed = 0;
    while (processed < kMaxEventsPerTick && g_main_context_pending(nullptr)) {
        g_main_context_iteration(nullptr, FALSE);
        ++processed;
    }

    if (window && window->shown()) {
        // Poll faster (4ms) while actively draining events, relax to 10ms when idle.
        const double next_interval = (processed >= kMaxEventsPerTick) ? 0.004 : 0.010;
        Fl::repeat_timeout(next_interval, &glib_pump_timeout, data);
    }
}

} // namespace

int main(int argc, char** argv) {
    crummy::WpeConfig config{};
    int win_w = 1024;
    int win_h = 720;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        } else if (arg == "--no-compositing") {
            config.no_compositing = true;
        } else if (arg == "--shm-only") {
            config.shm_only = true;
        } else if (arg == "--persistent") {
            config.ephemeral = false;
        } else if (arg == "--mem-limit-mb" && i + 1 < argc) {
            const int val = std::atoi(argv[++i]);
            if (val >= 32) {
                config.memory_limit_mb = static_cast<uint32_t>(val);
            }
        } else if (arg == "--width" && i + 1 < argc) {
            const int val = std::atoi(argv[++i]);
            if (val >= 360) {
                win_w = val;
            }
        } else if (arg == "--height" && i + 1 < argc) {
            const int val = std::atoi(argv[++i]);
            if (val >= 240) {
                win_h = val;
            }
        } else if (!arg.empty() && arg[0] != '-') {
            config.initial_url = arg;
        } else {
            std::cerr << "[CrummyHunt] Unknown option: " << arg << "\n";
            print_usage(argv[0]);
            return 1;
        }
    }

    // Set WebKit environment knobs BEFORE WebKit/GLib initializes any subprocesses.
    if (config.no_compositing) {
        setenv("WEBKIT_DISABLE_COMPOSITING_MODE", "1", 0);
    }
    if (config.shm_only) {
        setenv("WEBKIT_DISABLE_DMABUF_RENDERER", "1", 0);
    }
    // Prevent WebKit from spawning unnecessary media/GStreamer plugin scans at startup.
    setenv("WEBKIT_DISABLE_SANDBOX_THIS_IS_DANGEROUS", "0", 0);

    std::signal(SIGINT, &handle_posix_signal);
    std::signal(SIGTERM, &handle_posix_signal);

    // Configure minimalist FLTK look (zero GTK/GDK dependencies; widgets use FL_FLAT_BOX).
    Fl::scheme("none");
    Fl::visual(FL_RGB | FL_DOUBLE);

    crummy::BrowserWindow window(win_w, win_h, config);
    window.show(1, argv);

    // Integrate GLib main loop cleanly inside FLTK's timer scheduler.
    Fl::add_timeout(0.008, &glib_pump_timeout, &window);

    const int rc = Fl::run();

    // Ensure GLib timeout is removed and WPE/WebKit subprocesses are torn down cleanly.
    Fl::remove_timeout(&glib_pump_timeout, &window);
    window.shutdown_and_close();

    return rc;
}
