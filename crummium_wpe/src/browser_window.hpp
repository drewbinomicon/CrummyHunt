// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>

#include "gl_viewport.hpp"
#include "wpe_bridge.hpp"

namespace crummy {

// Minimalist, flat dark FLTK shell ("CrummyHunt") hosting:
// - Compact top toolbar (Back, Forward, Reload/Stop, URL input, RAM warning Cap setting, on-demand Media toggle)
// - Thin 2px load-progress hairline
// - Collapsible inline RAM warning banner (188 MB initial, then every +25 MB while Media mode is OFF)
// - Main CrummyGlViewport
class BrowserWindow : public Fl_Double_Window {
public:
    BrowserWindow(int w, int h, const WpeConfig& config);
    ~BrowserWindow() override;

    BrowserWindow(const BrowserWindow&) = delete;
    BrowserWindow& operator=(const BrowserWindow&) = delete;

    void resize(int x, int y, int w, int h) override;

    void focus_url_bar();
    void poll_memory_usage();
    void shutdown_and_close();

private:
    static constexpr int kToolbarHeight = 36;
    static constexpr int kProgressHeight = 2;
    static constexpr int kWarnBannerHeight = 32;

    void layout_children(int w, int h);
    void update_load_progress(bool loading, double progress);
    void update_nav_buttons(bool can_back, bool can_forward);
    void update_uri(const std::string& uri);
    void update_title(const std::string& title);

    void set_media_mode(bool enabled);
    void set_warning_cap_mb(uint32_t new_cap_mb);
    void show_memory_warning(uint32_t current_rss_mb, uint32_t next_step_mb);
    void hide_memory_warning();

    // Static FLTK widget callbacks.
    static void on_back_clicked(Fl_Widget* w, void* data);
    static void on_forward_clicked(Fl_Widget* w, void* data);
    static void on_reload_clicked(Fl_Widget* w, void* data);
    static void on_url_submitted(Fl_Widget* w, void* data);
    static void on_cap_submitted(Fl_Widget* w, void* data);
    static void on_media_toggle_clicked(Fl_Widget* w, void* data);
    static void on_enlarge_cap_clicked(Fl_Widget* w, void* data);
    static void on_enable_media_from_banner(Fl_Widget* w, void* data);
    static void on_dismiss_warn_clicked(Fl_Widget* w, void* data);
    static void on_window_close(Fl_Widget* w, void* data);

    std::unique_ptr<WpeBridge> bridge_;

    Fl_Group* toolbar_ = nullptr;
    Fl_Button* back_btn_ = nullptr;
    Fl_Button* forward_btn_ = nullptr;
    Fl_Button* reload_btn_ = nullptr;
    Fl_Input* url_input_ = nullptr;
    Fl_Box* cap_label_ = nullptr;
    Fl_Int_Input* cap_input_ = nullptr;
    Fl_Button* media_btn_ = nullptr;

    Fl_Box* progress_track_ = nullptr;
    Fl_Box* progress_fill_ = nullptr;

    Fl_Group* warn_banner_ = nullptr;
    Fl_Box* warn_text_ = nullptr;
    Fl_Button* warn_enlarge_btn_ = nullptr;
    Fl_Button* warn_media_btn_ = nullptr;
    Fl_Button* warn_dismiss_btn_ = nullptr;

    CrummyGlViewport* viewport_ = nullptr;

    uint32_t warn_cap_mb_ = 188;
    uint32_t warn_step_mb_ = 25;
    uint32_t next_warn_mb_ = 188;
    uint32_t last_rss_mb_ = 0;

    bool warn_visible_ = false;
    bool media_mode_ = false;
    bool is_loading_ = false;
    bool closed_ = false;
};

} // namespace crummy
