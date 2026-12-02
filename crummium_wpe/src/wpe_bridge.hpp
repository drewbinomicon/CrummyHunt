// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <wpe/fdo.h>
#include <wpe/fdo-egl.h>
#include <wpe/webkit.h>
#include <wpe/wpe.h>

namespace crummy {

struct WpeConfig {
    uint32_t initial_width = 1024;
    uint32_t initial_height = 700;
    float device_scale = 1.0f;
    bool ephemeral = true;
    bool shm_only = false;
    bool no_compositing = false;
    uint32_t memory_limit_mb = 384;
    uint32_t warn_threshold_mb = 188;
    uint32_t warn_step_mb = 25;
    std::string initial_url = "https://lite.duckduckgo.com/lite/";
    std::string data_dir;
    std::string cache_dir;
};

struct WpeCallbacks {
    std::function<void()> on_frame_ready;
    std::function<void(const std::string& uri)> on_uri_changed;
    std::function<void(const std::string& title)> on_title_changed;
    std::function<void(bool loading, double progress)> on_load_progress;
    std::function<void(bool can_back, bool can_forward)> on_nav_state_changed;
};

enum class RenderTransport {
    None,
    EglImage,
    ShmBuffer,
};

struct ShmFrameSnapshot {
    uint32_t width = 0;
    uint32_t height = 0;
    const uint8_t* rgba_pixels = nullptr;
};

// Toolkit-agnostic bridge between WPE WebKit / WPEBackend-fdo and an FLTK OpenGL viewport.
class WpeBridge {
public:
    WpeBridge(const WpeConfig& config, WpeCallbacks callbacks);
    ~WpeBridge();

    WpeBridge(const WpeBridge&) = delete;
    WpeBridge& operator=(const WpeBridge&) = delete;

    // Initializes WPEBackend-fdo and WebKitWebView.
    // Pass the active EGLDisplay when FLTK runs on an EGL context (Wayland / EGL-X11),
    // or EGL_NO_DISPLAY when FLTK runs on GLX (X11/XLibre) to engage SHM buffer export.
    bool initialize(EGLDisplay egl_display);

    // Explicitly shuts down WebKitWebView and releases WPE resources so no WebKitWebProcess leaks.
    void shutdown();

    bool is_initialized() const { return initialized_; }
    RenderTransport transport() const { return transport_; }

    // Frame handoff API called on the FLTK GL draw thread.
    bool has_pending_frame() const { return frame_dirty_; }

    // For RenderTransport::EglImage: acquires the latest exported EGLImageKHR.
    // Releases any previously active image once replaced. Returns EGL_NO_IMAGE_KHR if none.
    EGLImageKHR acquire_egl_image(uint32_t& out_width, uint32_t& out_height);

    // For RenderTransport::ShmBuffer: returns the latest RGBA8888 pixel buffer.
    bool acquire_shm_frame(ShmFrameSnapshot& out_frame);

    // Must be called after the GL quad has been drawn to signal WPE to produce the next frame.
    void notify_frame_displayed();

    // Navigation controls.
    void navigate(const std::string& raw_url);
    void go_back();
    void go_forward();
    void reload();
    void stop_loading();

    // On-demand heavy-site / media mode toggle (keeps heavy flags OFF at browser startup).
    // When enabled, activates MediaSource, WebAudio, WebGL, and on-demand HW acceleration,
    // raises memory pressure cap, and reloads the active page.
    void set_media_mode_enabled(bool enabled, bool reload_page = true);
    bool is_media_mode_enabled() const { return media_mode_enabled_; }

    // Adjusts WebKitMemoryPressureSettings dynamically when the user enlarges the RAM cap.
    void update_memory_pressure_limit(uint32_t hard_limit_mb);

    // Geometry and lifecycle.
    void resize(uint32_t width, uint32_t height, float device_scale);
    void set_focused(bool focused);

    // Input forwarding into WPE view backend.
    void dispatch_pointer_button(int32_t x, int32_t y, uint32_t button, bool pressed, uint32_t modifiers);
    void dispatch_pointer_motion(int32_t x, int32_t y, uint32_t modifiers);
    void dispatch_axis(int32_t x, int32_t y, uint32_t axis, int32_t value, uint32_t modifiers);
    void dispatch_key(uint32_t keysym, uint32_t hardware_keycode, bool pressed, uint32_t modifiers);

private:
    static uint32_t now_ms();
    static std::string normalize_url(const std::string& input);

    void configure_low_ram_settings(WebKitSettings* settings);
    void emit_nav_state();

    // WPEBackend-fdo export callbacks.
    static void on_export_fdo_egl_image(void* data, struct wpe_fdo_egl_exported_image* image);
    static void on_export_egl_image(void* data, EGLImageKHR image);
    static void on_export_shm_buffer(void* data, struct wpe_fdo_shm_exported_buffer* buffer);

    void handle_fdo_egl_image(struct wpe_fdo_egl_exported_image* image);
    void handle_legacy_egl_image(EGLImageKHR image);
    void handle_shm_buffer(struct wpe_fdo_shm_exported_buffer* buffer);

    // WebKit GObject signal handlers.
    static void on_load_changed(WebKitWebView* view, WebKitLoadEvent event, gpointer user_data);
    static void on_notify_uri(GObject* object, GParamSpec* pspec, gpointer user_data);
    static void on_notify_title(GObject* object, GParamSpec* pspec, gpointer user_data);
    static void on_notify_progress(GObject* object, GParamSpec* pspec, gpointer user_data);
    static gboolean on_decide_policy(WebKitWebView* view,
                                     WebKitPolicyDecision* decision,
                                     WebKitPolicyDecisionType type,
                                     gpointer user_data);
    static void on_web_process_terminated(WebKitWebView* view,
                                          WebKitWebProcessTerminationReason reason,
                                          gpointer user_data);

    WpeConfig config_;
    WpeCallbacks callbacks_;
    bool initialized_ = false;
    bool shutting_down_ = false;
    bool media_mode_enabled_ = false;
    RenderTransport transport_ = RenderTransport::None;

    uint32_t width_ = 1024;
    uint32_t height_ = 700;
    float scale_ = 1.0f;
    bool is_loading_ = false;

    struct wpe_view_backend_exportable_fdo* exportable_ = nullptr;
    struct wpe_view_backend* wpe_backend_ = nullptr;

    WebKitWebContext* web_context_ = nullptr;
#if defined(CRUMMY_WPE_API_2)
    WebKitNetworkSession* network_session_ = nullptr;
#else
    WebKitWebsiteDataManager* data_manager_ = nullptr;
#endif
    WebKitSettings* settings_ = nullptr;
    WebKitWebView* web_view_ = nullptr;

    // EGLImage frame state.
    struct wpe_fdo_egl_exported_image* current_fdo_image_ = nullptr;
    struct wpe_fdo_egl_exported_image* pending_fdo_image_ = nullptr;
    EGLImageKHR current_legacy_egl_image_ = EGL_NO_IMAGE_KHR;
    EGLImageKHR pending_legacy_egl_image_ = EGL_NO_IMAGE_KHR;

    // SHM frame state (RGBA8888 tightly packed for universal GL/GLES upload).
    std::vector<uint8_t> shm_rgba_buffer_;
    uint32_t shm_width_ = 0;
    uint32_t shm_height_ = 0;

    bool frame_dirty_ = false;
    bool awaiting_frame_complete_ = false;
};

} // namespace crummy
