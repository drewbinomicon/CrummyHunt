// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#pragma once

#include <memory>
#include <string>

#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Input.H>

#include "gl_viewport.hpp"
#include "wpe_bridge.hpp"

namespace crummy {

// Minimalist, flat dark FLTK shell ("CrummyHunt") hosting a compact top toolbar
// (Back, Forward, Reload/Stop, URL input) above the CrummyGlViewport.
class BrowserWindow : public Fl_Double_Window {
public:
    BrowserWindow(int w, int h, const WpeConfig& config);
    ~BrowserWindow() override;

    BrowserWindow(const BrowserWindow&) = delete;
    BrowserWindow& operator=(const BrowserWindow&) = delete;

    void focus_url_bar();
    void shutdown_and_close();

private:
    static constexpr int kToolbarHeight = 36;
    static constexpr int kProgressHeight = 2;

    void update_load_progress(bool loading, double progress);
    void update_nav_buttons(bool can_back, bool can_forward);
    void update_uri(const std::string& uri);
    void update_title(const std::string& title);

    // Static FLTK widget callbacks.
    static void on_back_clicked(Fl_Widget* w, void* data);
    static void on_forward_clicked(Fl_Widget* w, void* data);
    static void on_reload_clicked(Fl_Widget* w, void* data);
    static void on_url_submitted(Fl_Widget* w, void* data);
    static void on_window_close(Fl_Widget* w, void* data);

    std::unique_ptr<WpeBridge> bridge_;

    Fl_Group* toolbar_ = nullptr;
    Fl_Button* back_btn_ = nullptr;
    Fl_Button* forward_btn_ = nullptr;
    Fl_Button* reload_btn_ = nullptr;
    Fl_Input* url_input_ = nullptr;

    Fl_Box* progress_track_ = nullptr;
    Fl_Box* progress_fill_ = nullptr;

    CrummyGlViewport* viewport_ = nullptr;

    bool is_loading_ = false;
    bool closed_ = false;
};

} // namespace crummy
