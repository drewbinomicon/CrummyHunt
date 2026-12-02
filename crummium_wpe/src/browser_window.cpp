// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#include "browser_window.hpp"

#include <algorithm>
#include <cmath>

#include <FL/Fl.H>

namespace crummy {

namespace {

constexpr Fl_Color kBgWindow      = 0x16181c00;
constexpr Fl_Color kBgToolbar     = 0x1e212700;
constexpr Fl_Color kBgButton      = 0x282c3400;
constexpr Fl_Color kBgButtonDown  = 0x353b4600;
constexpr Fl_Color kBgInput       = 0x12141800;
constexpr Fl_Color kFgPrimary     = 0xe6e8ec00;
constexpr Fl_Color kFgDisabled    = 0x62687500;
constexpr Fl_Color kAccentBlue    = 0x3b82f600;
constexpr Fl_Color kDividerColor  = 0x2a2f3a00;

void style_flat_button(Fl_Button* btn) {
    btn->box(FL_FLAT_BOX);
    btn->down_box(FL_FLAT_BOX);
    btn->color(kBgButton, kBgButtonDown);
    btn->labelcolor(kFgPrimary);
    btn->labelsize(13);
    btn->labelfont(FL_HELVETICA_BOLD);
    btn->clear_visible_focus();
}

} // namespace

BrowserWindow::BrowserWindow(int w, int h, const WpeConfig& config)
    : Fl_Double_Window(w, h, CRUMMY_APP_NAME) {
    color(kBgWindow);
    size_range(360, 240);

    WpeCallbacks wpe_cbs{};
    wpe_cbs.on_frame_ready = [this]() {
        if (viewport_ && !closed_) {
            viewport_->redraw();
        }
    };
    wpe_cbs.on_uri_changed = [this](const std::string& uri) {
        update_uri(uri);
    };
    wpe_cbs.on_title_changed = [this](const std::string& title) {
        update_title(title);
    };
    wpe_cbs.on_load_progress = [this](bool loading, double progress) {
        update_load_progress(loading, progress);
    };
    wpe_cbs.on_nav_state_changed = [this](bool can_back, bool can_forward) {
        update_nav_buttons(can_back, can_forward);
    };

    WpeConfig bridge_cfg = config;
    bridge_cfg.initial_width = static_cast<uint32_t>(std::max(w, 1));
    bridge_cfg.initial_height = static_cast<uint32_t>(std::max(h - kToolbarHeight - kProgressHeight, 1));
    bridge_ = std::make_unique<WpeBridge>(bridge_cfg, std::move(wpe_cbs));

    begin();

    // -------------------------------------------------------------------------
    // Top Toolbar: [ < ] [ > ] [ R ] [ URL Bar ]
    // -------------------------------------------------------------------------
    toolbar_ = new Fl_Group(0, 0, w, kToolbarHeight);
    toolbar_->box(FL_FLAT_BOX);
    toolbar_->color(kBgToolbar);
    toolbar_->begin();

    constexpr int pad = 5;
    constexpr int btn_w = 28;
    constexpr int btn_h = kToolbarHeight - pad * 2;
    int x = pad;

    back_btn_ = new Fl_Button(x, pad, btn_w, btn_h, "<");
    style_flat_button(back_btn_);
    back_btn_->tooltip("Back (Alt+Left)");
    back_btn_->callback(&BrowserWindow::on_back_clicked, this);
    back_btn_->deactivate();
    x += btn_w + 4;

    forward_btn_ = new Fl_Button(x, pad, btn_w, btn_h, ">");
    style_flat_button(forward_btn_);
    forward_btn_->tooltip("Forward (Alt+Right)");
    forward_btn_->callback(&BrowserWindow::on_forward_clicked, this);
    forward_btn_->deactivate();
    x += btn_w + 4;

    reload_btn_ = new Fl_Button(x, pad, btn_w, btn_h, "R");
    style_flat_button(reload_btn_);
    reload_btn_->tooltip("Reload / Stop (Ctrl+R)");
    reload_btn_->callback(&BrowserWindow::on_reload_clicked, this);
    x += btn_w + 6;

    const int url_w = std::max(w - x - pad, 120);
    url_input_ = new Fl_Input(x, pad, url_w, btn_h);
    url_input_->box(FL_FLAT_BOX);
    url_input_->color(kBgInput);
    url_input_->textcolor(kFgPrimary);
    url_input_->cursor_color(kAccentBlue);
    url_input_->selection_color(kAccentBlue);
    url_input_->textsize(13);
    url_input_->textfont(FL_COURIER);
    url_input_->when(FL_WHEN_ENTER_KEY_ALWAYS);
    url_input_->value(config.initial_url.c_str());
    url_input_->callback(&BrowserWindow::on_url_submitted, this);

    toolbar_->resizable(url_input_);
    toolbar_->end();

    // -------------------------------------------------------------------------
    // Thin 2px Load Progress Hairline
    // -------------------------------------------------------------------------
    progress_track_ = new Fl_Box(0, kToolbarHeight, w, kProgressHeight);
    progress_track_->box(FL_FLAT_BOX);
    progress_track_->color(kDividerColor);

    progress_fill_ = new Fl_Box(0, kToolbarHeight, 0, kProgressHeight);
    progress_fill_->box(FL_FLAT_BOX);
    progress_fill_->color(kAccentBlue);
    progress_fill_->hide();

    // -------------------------------------------------------------------------
    // Main WPE OpenGL Viewport
    // -------------------------------------------------------------------------
    ViewportShortcuts shortcuts{};
    shortcuts.on_focus_url_bar = [this]() { focus_url_bar(); };
    shortcuts.on_navigate_back = [this]() { if (bridge_) bridge_->go_back(); };
    shortcuts.on_navigate_forward = [this]() { if (bridge_) bridge_->go_forward(); };
    shortcuts.on_reload = [this]() { if (bridge_) bridge_->reload(); };
    shortcuts.on_quit = [this]() { shutdown_and_close(); };

    const int vp_y = kToolbarHeight + kProgressHeight;
    const int vp_h = std::max(h - vp_y, 1);
    viewport_ = new CrummyGlViewport(0, vp_y, w, vp_h, bridge_.get(), std::move(shortcuts));

    resizable(viewport_);
    end();

    callback(&BrowserWindow::on_window_close, this);
}

BrowserWindow::~BrowserWindow() {
    if (viewport_) {
        viewport_->release_gl_resources();
    }
    if (bridge_) {
        bridge_->shutdown();
    }
}

void BrowserWindow::focus_url_bar() {
    if (!url_input_) {
        return;
    }
    url_input_->take_focus();
    url_input_->position(0, static_cast<int>(url_input_->size()));
}

void BrowserWindow::shutdown_and_close() {
    if (closed_) {
        return;
    }
    closed_ = true;

    if (viewport_) {
        viewport_->release_gl_resources();
    }
    if (bridge_) {
        bridge_->shutdown();
    }
    hide();
}

void BrowserWindow::update_load_progress(bool loading, double progress) {
    is_loading_ = loading;
    if (reload_btn_) {
        reload_btn_->label(loading ? "X" : "R");
        reload_btn_->redraw();
    }
    if (!progress_fill_) {
        return;
    }
    if (!loading || progress >= 1.0) {
        progress_fill_->hide();
        if (progress_track_) {
            progress_track_->redraw();
        }
        return;
    }
    const double clamped = std::clamp(progress, 0.05, 0.98);
    const int bar_w = static_cast<int>(std::round(clamped * static_cast<double>(w())));
    progress_fill_->resize(0, kToolbarHeight, bar_w, kProgressHeight);
    progress_fill_->show();
    progress_fill_->redraw();
}

void BrowserWindow::update_nav_buttons(bool can_back, bool can_forward) {
    if (back_btn_) {
        if (can_back) {
            back_btn_->activate();
            back_btn_->labelcolor(kFgPrimary);
        } else {
            back_btn_->deactivate();
            back_btn_->labelcolor(kFgDisabled);
        }
        back_btn_->redraw();
    }
    if (forward_btn_) {
        if (can_forward) {
            forward_btn_->activate();
            forward_btn_->labelcolor(kFgPrimary);
        } else {
            forward_btn_->deactivate();
            forward_btn_->labelcolor(kFgDisabled);
        }
        forward_btn_->redraw();
    }
}

void BrowserWindow::update_uri(const std::string& uri) {
    if (url_input_ && Fl::focus() != url_input_) {
        url_input_->value(uri.c_str());
    }
}

void BrowserWindow::update_title(const std::string& title) {
    if (title.empty()) {
        copy_label(CRUMMY_APP_NAME);
    } else {
        const std::string full = title + " - " + CRUMMY_APP_NAME;
        copy_label(full.c_str());
    }
}

void BrowserWindow::on_back_clicked(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (self && self->bridge_) {
        self->bridge_->go_back();
    }
}

void BrowserWindow::on_forward_clicked(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (self && self->bridge_) {
        self->bridge_->go_forward();
    }
}

void BrowserWindow::on_reload_clicked(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (self && self->bridge_) {
        self->bridge_->reload();
    }
}

void BrowserWindow::on_url_submitted(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (self && self->bridge_ && self->url_input_) {
        self->bridge_->navigate(self->url_input_->value());
        if (self->viewport_) {
            Fl::focus(self->viewport_);
        }
    }
}

void BrowserWindow::on_window_close(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (self) {
        self->shutdown_and_close();
    }
}

} // namespace crummy
