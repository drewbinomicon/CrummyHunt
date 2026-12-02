// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#include "browser_window.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include <FL/Fl.H>

#include "mem_monitor.hpp"

namespace crummy {

namespace {

constexpr Fl_Color kBgWindow      = 0x16181c00;
constexpr Fl_Color kBgToolbar     = 0x1e212700;
constexpr Fl_Color kBgButton      = 0x282c3400;
constexpr Fl_Color kBgButtonDown  = 0x353b4600;
constexpr Fl_Color kBgInput       = 0x12141800;
constexpr Fl_Color kFgPrimary     = 0xe6e8ec00;
constexpr Fl_Color kFgMuted       = 0x9aa2b100;
constexpr Fl_Color kFgDisabled    = 0x62687500;
constexpr Fl_Color kAccentBlue    = 0x3b82f600;
constexpr Fl_Color kAccentBlueDn  = 0x2563eb00;
constexpr Fl_Color kDividerColor  = 0x2a2f3a00;
constexpr Fl_Color kWarnBg        = 0x3a281000;
constexpr Fl_Color kWarnText      = 0xfcd34d00;
constexpr Fl_Color kWarnBtnBg     = 0x52391600;
constexpr Fl_Color kWarnBtnDn     = 0x6b4b1e00;

void style_flat_button(Fl_Button* btn, Fl_Color bg = kBgButton, Fl_Color down = kBgButtonDown) {
    btn->box(FL_FLAT_BOX);
    btn->down_box(FL_FLAT_BOX);
    btn->color(bg, down);
    btn->labelcolor(kFgPrimary);
    btn->labelsize(12);
    btn->labelfont(FL_HELVETICA_BOLD);
    btn->clear_visible_focus();
}

} // namespace

BrowserWindow::BrowserWindow(int w, int h, const WpeConfig& config)
    : Fl_Double_Window(w, h, CRUMMY_APP_NAME),
      warn_cap_mb_(std::max<uint32_t>(config.warn_threshold_mb, 64u)),
      warn_step_mb_(std::max<uint32_t>(config.warn_step_mb, 5u)),
      next_warn_mb_(std::max<uint32_t>(config.warn_threshold_mb, 64u)) {
    color(kBgWindow);
    size_range(520, 260);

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
    // Top Toolbar: [ < ] [ > ] [ R ] [ URL Bar ] [ Cap: 188 ] [ Media: OFF ]
    // -------------------------------------------------------------------------
    toolbar_ = new Fl_Group(0, 0, w, kToolbarHeight);
    toolbar_->box(FL_FLAT_BOX);
    toolbar_->color(kBgToolbar);
    toolbar_->begin();

    constexpr int pad = 5;
    constexpr int btn_w = 28;
    constexpr int btn_h = kToolbarHeight - pad * 2;
    constexpr int cap_lbl_w = 34;
    constexpr int cap_in_w = 46;
    constexpr int media_btn_w = 88;
    const int right_cluster_w = cap_lbl_w + cap_in_w + 6 + media_btn_w + pad;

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

    const int url_w = std::max(w - x - right_cluster_w - 6, 120);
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

    int rx = x + url_w + 6;

    cap_label_ = new Fl_Box(rx, pad, cap_lbl_w, btn_h, "Cap:");
    cap_label_->box(FL_NO_BOX);
    cap_label_->labelcolor(kFgMuted);
    cap_label_->labelsize(11);
    cap_label_->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
    rx += cap_lbl_w + 2;

    char cap_buf[16];
    std::snprintf(cap_buf, sizeof(cap_buf), "%u", warn_cap_mb_);
    cap_input_ = new Fl_Int_Input(rx, pad, cap_in_w, btn_h);
    cap_input_->box(FL_FLAT_BOX);
    cap_input_->color(kBgInput);
    cap_input_->textcolor(kFgPrimary);
    cap_input_->cursor_color(kAccentBlue);
    cap_input_->selection_color(kAccentBlue);
    cap_input_->textsize(12);
    cap_input_->textfont(FL_COURIER);
    cap_input_->when(FL_WHEN_ENTER_KEY_ALWAYS | FL_WHEN_RELEASE);
    cap_input_->value(cap_buf);
    cap_input_->tooltip("RAM warning cap in MB (warns every +25 MB while Media is OFF). Press Enter to apply.");
    cap_input_->callback(&BrowserWindow::on_cap_submitted, this);
    rx += cap_in_w + 6;

    media_btn_ = new Fl_Button(rx, pad, media_btn_w, btn_h, "Media: OFF");
    style_flat_button(media_btn_);
    media_btn_->tooltip("Enable heavy flags on demand (MSE, WebAudio, WebGL, HW on-demand) and silence RAM warnings");
    media_btn_->callback(&BrowserWindow::on_media_toggle_clicked, this);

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
    // Collapsible Inline RAM Warning Banner (hidden until RSS >= warn_cap_mb_)
    // -------------------------------------------------------------------------
    const int warn_y = kToolbarHeight + kProgressHeight;
    warn_banner_ = new Fl_Group(0, warn_y, w, kWarnBannerHeight);
    warn_banner_->box(FL_FLAT_BOX);
    warn_banner_->color(kWarnBg);
    warn_banner_->begin();

    constexpr int wb_pad = 4;
    constexpr int wb_h = kWarnBannerHeight - wb_pad * 2;
    constexpr int enlarge_w = 88;
    constexpr int enable_w = 104;
    constexpr int dismiss_w = 24;
    const int warn_btns_w = enlarge_w + 6 + enable_w + 6 + dismiss_w + 8;

    warn_text_ = new Fl_Box(10, wb_pad, std::max(w - warn_btns_w - 14, 120), wb_h, "");
    warn_text_->box(FL_NO_BOX);
    warn_text_->labelcolor(kWarnText);
    warn_text_->labelsize(12);
    warn_text_->labelfont(FL_HELVETICA_BOLD);
    warn_text_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    int bx = w - warn_btns_w;
    warn_enlarge_btn_ = new Fl_Button(bx, wb_pad, enlarge_w, wb_h, "+50 MB Cap");
    style_flat_button(warn_enlarge_btn_, kWarnBtnBg, kWarnBtnDn);
    warn_enlarge_btn_->callback(&BrowserWindow::on_enlarge_cap_clicked, this);
    bx += enlarge_w + 6;

    warn_media_btn_ = new Fl_Button(bx, wb_pad, enable_w, wb_h, "Enable Media");
    style_flat_button(warn_media_btn_, kAccentBlue, kAccentBlueDn);
    warn_media_btn_->callback(&BrowserWindow::on_enable_media_from_banner, this);
    bx += enable_w + 6;

    warn_dismiss_btn_ = new Fl_Button(bx, wb_pad, dismiss_w, wb_h, "X");
    style_flat_button(warn_dismiss_btn_, kWarnBtnBg, kWarnBtnDn);
    warn_dismiss_btn_->tooltip("Dismiss until next +25 MB step");
    warn_dismiss_btn_->callback(&BrowserWindow::on_dismiss_warn_clicked, this);

    warn_banner_->resizable(warn_text_);
    warn_banner_->end();
    warn_banner_->hide();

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

void BrowserWindow::resize(int x, int y, int w, int h) {
    Fl_Double_Window::resize(x, y, w, h);
    layout_children(w, h);
}

void BrowserWindow::layout_children(int w, int h) {
    if (toolbar_) {
        toolbar_->resize(0, 0, w, kToolbarHeight);
    }
    if (progress_track_) {
        progress_track_->resize(0, kToolbarHeight, w, kProgressHeight);
    }

    int vp_y = kToolbarHeight + kProgressHeight;
    if (warn_banner_) {
        warn_banner_->resize(0, vp_y, w, kWarnBannerHeight);
        if (warn_visible_) {
            vp_y += kWarnBannerHeight;
        }
    }

    if (viewport_) {
        viewport_->resize(0, vp_y, w, std::max(h - vp_y, 1));
    }
}

void BrowserWindow::focus_url_bar() {
    if (!url_input_) {
        return;
    }
    url_input_->take_focus();
    url_input_->position(0, static_cast<int>(url_input_->size()));
}

void BrowserWindow::poll_memory_usage() {
    if (closed_ || !bridge_ || !bridge_->is_initialized()) {
        return;
    }

    // When the user explicitly enabled Media/Heavy flags via the button, suppress RAM warnings.
    if (media_mode_) {
        if (warn_visible_) {
            hide_memory_warning();
        }
        return;
    }

    const MemorySample sample = read_process_tree_rss_mb();
    last_rss_mb_ = sample.total_rss_mb;

    // Re-arm the initial warning cap cleanly if RSS drops comfortably below the threshold.
    if (sample.total_rss_mb + 15u < warn_cap_mb_) {
        next_warn_mb_ = warn_cap_mb_;
        if (warn_visible_) {
            hide_memory_warning();
        }
        return;
    }

    // Trigger warning at warn_cap_mb_ (default 188 MB) and again every +25 MB step.
    if (sample.total_rss_mb >= next_warn_mb_) {
        const uint32_t steps_past = (sample.total_rss_mb >= warn_cap_mb_)
            ? ((sample.total_rss_mb - warn_cap_mb_) / warn_step_mb_)
            : 0u;
        next_warn_mb_ = warn_cap_mb_ + (steps_past + 1u) * warn_step_mb_;
        show_memory_warning(sample.total_rss_mb, next_warn_mb_);
    }
}

void BrowserWindow::set_media_mode(bool enabled) {
    media_mode_ = enabled;

    if (media_btn_) {
        media_btn_->label(enabled ? "Media: ON" : "Media: OFF");
        media_btn_->color(enabled ? kAccentBlue : kBgButton, enabled ? kAccentBlueDn : kBgButtonDown);
        media_btn_->redraw();
    }

    if (enabled) {
        hide_memory_warning();
    } else {
        // Re-arm warning threshold when returning to strict low-RAM mode.
        next_warn_mb_ = warn_cap_mb_;
    }

    if (bridge_) {
        bridge_->set_media_mode_enabled(enabled, true);
    }
}

void BrowserWindow::set_warning_cap_mb(uint32_t new_cap_mb) {
    warn_cap_mb_ = std::clamp<uint32_t>(new_cap_mb, 64u, 4096u);

    if (cap_input_) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%u", warn_cap_mb_);
        cap_input_->value(buf);
    }

    if (last_rss_mb_ < warn_cap_mb_) {
        next_warn_mb_ = warn_cap_mb_;
        hide_memory_warning();
    } else {
        const uint32_t steps_past = (last_rss_mb_ - warn_cap_mb_) / warn_step_mb_;
        next_warn_mb_ = warn_cap_mb_ + (steps_past + 1u) * warn_step_mb_;
        if (warn_visible_) {
            show_memory_warning(last_rss_mb_, next_warn_mb_);
        }
    }

    if (bridge_ && !media_mode_) {
        bridge_->update_memory_pressure_limit(warn_cap_mb_ + 128u);
    }
}

void BrowserWindow::show_memory_warning(uint32_t current_rss_mb, uint32_t next_step_mb) {
    char msg[160];
    std::snprintf(
        msg,
        sizeof(msg),
        "RAM warning: %u MB RSS (cap %u MB; next warning at %u MB)",
        current_rss_mb,
        warn_cap_mb_,
        next_step_mb);

    std::fprintf(stderr, "[CrummyHunt] %s\n", msg);

    if (warn_text_) {
        warn_text_->copy_label(msg);
    }
    if (!warn_visible_ && warn_banner_) {
        warn_visible_ = true;
        warn_banner_->show();
        layout_children(w(), h());
    }
    if (warn_banner_) {
        warn_banner_->redraw();
    }
}

void BrowserWindow::hide_memory_warning() {
    if (!warn_visible_) {
        return;
    }
    warn_visible_ = false;
    if (warn_banner_) {
        warn_banner_->hide();
    }
    layout_children(w(), h());
    redraw();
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

void BrowserWindow::on_cap_submitted(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (!self || !self->cap_input_) {
        return;
    }
    const int parsed = std::atoi(self->cap_input_->value());
    if (parsed >= 64) {
        self->set_warning_cap_mb(static_cast<uint32_t>(parsed));
    } else {
        self->set_warning_cap_mb(self->warn_cap_mb_);
    }
    if (self->viewport_) {
        Fl::focus(self->viewport_);
    }
}

void BrowserWindow::on_media_toggle_clicked(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (self) {
        self->set_media_mode(!self->media_mode_);
    }
}

void BrowserWindow::on_enlarge_cap_clicked(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (self) {
        self->set_warning_cap_mb(self->warn_cap_mb_ + 50u);
    }
}

void BrowserWindow::on_enable_media_from_banner(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (self) {
        self->set_media_mode(true);
    }
}

void BrowserWindow::on_dismiss_warn_clicked(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (self) {
        self->hide_memory_warning();
    }
}

void BrowserWindow::on_window_close(Fl_Widget* /*w*/, void* data) {
    auto* self = static_cast<BrowserWindow*>(data);
    if (self) {
        self->shutdown_and_close();
    }
}

} // namespace crummy
