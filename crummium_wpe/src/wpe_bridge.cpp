// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#include "wpe_bridge.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>

#include <glib.h>
#include <wayland-server-core.h>
#include <wayland-server-protocol.h>

namespace crummy {

namespace {

// Safely sets a boolean GObject property if present on the installed WPE WebKit version.
void set_bool_property_if_supported(GObject* obj, const char* prop_name, gboolean value) {
    GObjectClass* klass = G_OBJECT_GET_CLASS(obj);
    if (klass && g_object_class_find_property(klass, prop_name)) {
        g_object_set(obj, prop_name, value, nullptr);
    }
}

// Safely sets an enum GObject property by nick or integer value if supported.
void set_enum_property_if_supported(GObject* obj, const char* prop_name, int enum_value) {
    GObjectClass* klass = G_OBJECT_GET_CLASS(obj);
    if (klass && g_object_class_find_property(klass, prop_name)) {
        g_object_set(obj, prop_name, enum_value, nullptr);
    }
}

void destroy_view_backend_notify(gpointer /*user_data*/) {
    // Lifetime of wpe_view_backend_exportable_fdo is explicitly owned by WpeBridge::shutdown().
}

} // namespace

WpeBridge::WpeBridge(const WpeConfig& config, WpeCallbacks callbacks)
    : config_(config),
      callbacks_(std::move(callbacks)),
      width_(config.initial_width),
      height_(config.initial_height),
      scale_(config.device_scale) {}

WpeBridge::~WpeBridge() {
    shutdown();
}

uint32_t WpeBridge::now_ms() {
    using namespace std::chrono;
    const auto ms = duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    return static_cast<uint32_t>(ms & 0xFFFFFFFFu);
}

std::string WpeBridge::normalize_url(const std::string& input) {
    std::string trimmed = input;
    auto is_space = [](unsigned char ch) { return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'; };
    while (!trimmed.empty() && is_space(static_cast<unsigned char>(trimmed.front()))) {
        trimmed.erase(trimmed.begin());
    }
    while (!trimmed.empty() && is_space(static_cast<unsigned char>(trimmed.back()))) {
        trimmed.pop_back();
    }
    if (trimmed.empty()) {
        return "about:blank";
    }
    if (trimmed.find("://") != std::string::npos ||
        trimmed.rfind("about:", 0) == 0 ||
        trimmed.rfind("data:", 0) == 0 ||
        trimmed.rfind("file:", 0) == 0) {
        return trimmed;
    }
    return "https://" + trimmed;
}

bool WpeBridge::initialize(EGLDisplay egl_display) {
    if (initialized_) {
        return true;
    }

    if (!wpe_loader_init("libWPEBackend-fdo-1.0.so")) {
        std::fprintf(stderr, "[CrummyHunt] Warning: wpe_loader_init(libWPEBackend-fdo-1.0.so) returned false; trying default loader.\n");
        wpe_loader_init("libWPEBackend-fdo-1.0.so.1");
    }

    const bool can_use_egl = !config_.shm_only && (egl_display != EGL_NO_DISPLAY);

    if (can_use_egl && wpe_fdo_initialize_for_egl_display(egl_display)) {
        static struct wpe_view_backend_exportable_fdo_egl_client egl_client{};
        egl_client.export_egl_image = &WpeBridge::on_export_egl_image;
        egl_client.export_fdo_egl_image = &WpeBridge::on_export_fdo_egl_image;
#if defined(WPE_FDO_CHECK_VERSION) && WPE_FDO_CHECK_VERSION(1, 10, 0)
        egl_client.export_shm_buffer = &WpeBridge::on_export_shm_buffer;
#endif

        exportable_ = wpe_view_backend_exportable_fdo_egl_create(
            &egl_client, this, width_, height_);

        if (exportable_) {
            transport_ = RenderTransport::EglImage;
            std::fprintf(stderr, "[CrummyHunt] Render bridge: WPE FDO EGLImage zero-copy.\n");
        }
    }

    // Fallback to SHM shared-memory buffer export (required on X11/GLX or when --shm-only is passed).
    if (!exportable_) {
#if defined(WPE_FDO_CHECK_VERSION) && WPE_FDO_CHECK_VERSION(1, 10, 0)
        if (!wpe_fdo_initialize_shm()) {
            std::fprintf(stderr, "[CrummyHunt] Error: wpe_fdo_initialize_shm() failed.\n");
            return false;
        }
#endif
        static struct wpe_view_backend_exportable_fdo_client shm_client{};
#if defined(WPE_FDO_CHECK_VERSION) && WPE_FDO_CHECK_VERSION(1, 10, 0)
        shm_client.export_shm_buffer = &WpeBridge::on_export_shm_buffer;
#endif

        exportable_ = wpe_view_backend_exportable_fdo_create(
            &shm_client, this, width_, height_);

        if (!exportable_) {
            std::fprintf(stderr, "[CrummyHunt] Error: Failed to create WPE FDO exportable view backend.\n");
            return false;
        }

        transport_ = RenderTransport::ShmBuffer;
        std::fprintf(stderr, "[CrummyHunt] Render bridge: WPE FDO SHM buffer fallback (X11/GLX compatible).\n");
    }

    wpe_backend_ = wpe_view_backend_exportable_fdo_get_view_backend(exportable_);
    if (!wpe_backend_) {
        std::fprintf(stderr, "[CrummyHunt] Error: wpe_view_backend_exportable_fdo_get_view_backend returned null.\n");
        shutdown();
        return false;
    }

    // -------------------------------------------------------------------------
    // Aggressive Low-RAM WebKitContext / WebsiteDataManager / MemoryPressure
    // -------------------------------------------------------------------------
    const uint32_t initial_hard_limit = std::max<uint32_t>(
        config_.memory_limit_mb,
        config_.warn_threshold_mb + 128u);

    WebKitMemoryPressureSettings* mem_pressure = webkit_memory_pressure_settings_new();
    webkit_memory_pressure_settings_set_memory_limit(mem_pressure, initial_hard_limit);
    webkit_memory_pressure_settings_set_conservative_threshold(mem_pressure, 0.50);
    webkit_memory_pressure_settings_set_strict_threshold(mem_pressure, 0.75);
    webkit_memory_pressure_settings_set_kill_threshold(mem_pressure, 0.95);
    webkit_memory_pressure_settings_set_poll_interval(mem_pressure, 10.0);

#if defined(CRUMMY_WPE_API_2)
    web_context_ = WEBKIT_WEB_CONTEXT(g_object_new(
        WEBKIT_TYPE_WEB_CONTEXT,
        "memory-pressure-settings", mem_pressure,
        nullptr));

    // Disable in-memory back/forward page caches and minimize resource caching.
    webkit_web_context_set_cache_model(web_context_, WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER);

    if (config_.ephemeral) {
        network_session_ = webkit_network_session_new_ephemeral();
    } else {
        const char* data_dir = config_.data_dir.empty() ? nullptr : config_.data_dir.c_str();
        const char* cache_dir = config_.cache_dir.empty() ? nullptr : config_.cache_dir.c_str();
        network_session_ = webkit_network_session_new(data_dir, cache_dir);
    }
    webkit_network_session_set_memory_pressure_settings(mem_pressure);
#else
    if (config_.ephemeral) {
        web_context_ = webkit_web_context_new_ephemeral();
    } else {
        data_manager_ = webkit_website_data_manager_new(
            "base-data-directory", config_.data_dir.empty() ? nullptr : config_.data_dir.c_str(),
            "base-cache-directory", config_.cache_dir.empty() ? nullptr : config_.cache_dir.c_str(),
            nullptr);
        web_context_ = webkit_web_context_new_with_website_data_manager(data_manager_);
    }

    // Mandatory: disable in-memory back/forward page caches and minimize disk/RAM caches.
    webkit_web_context_set_cache_model(web_context_, WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER);

    // Mandatory: force a single shared secondary WebKitWebProcess.
    webkit_web_context_set_process_model(web_context_, WEBKIT_PROCESS_MODEL_SHARED_SECONDARY_PROCESS);

    // Apply memory pressure settings to the website data manager when available.
    WebKitWebsiteDataManager* active_mgr = webkit_web_context_get_website_data_manager(web_context_);
    if (active_mgr) {
        webkit_website_data_manager_set_memory_pressure_settings(mem_pressure);
    }
#endif

    webkit_memory_pressure_settings_free(mem_pressure);

    // -------------------------------------------------------------------------
    // Aggressive Low-RAM WebKitSettings
    // -------------------------------------------------------------------------
    settings_ = webkit_settings_new();
    configure_low_ram_settings(settings_);

    // -------------------------------------------------------------------------
    // Create the single WebKitWebView bound to our exportable WPE view backend
    // -------------------------------------------------------------------------
    WebKitWebViewBackend* view_backend = webkit_web_view_backend_new(
        wpe_backend_, &destroy_view_backend_notify, this);

#if defined(CRUMMY_WPE_API_2)
    web_view_ = WEBKIT_WEB_VIEW(g_object_new(
        WEBKIT_TYPE_WEB_VIEW,
        "backend", view_backend,
        "web-context", web_context_,
        "network-session", network_session_,
        "settings", settings_,
        nullptr));
#else
    web_view_ = webkit_web_view_new_with_context(view_backend, web_context_);
    webkit_web_view_set_settings(web_view_, settings_);
#endif

    if (!web_view_) {
        std::fprintf(stderr, "[CrummyHunt] Error: Failed to instantiate WebKitWebView.\n");
        shutdown();
        return false;
    }

    g_object_ref_sink(web_view_);

    // Connect GObject signals for minimal UI synchronization and single-view enforcement.
    g_signal_connect(web_view_, "load-changed", G_CALLBACK(&WpeBridge::on_load_changed), this);
    g_signal_connect(web_view_, "notify::uri", G_CALLBACK(&WpeBridge::on_notify_uri), this);
    g_signal_connect(web_view_, "notify::title", G_CALLBACK(&WpeBridge::on_notify_title), this);
    g_signal_connect(web_view_, "notify::estimated-load-progress", G_CALLBACK(&WpeBridge::on_notify_progress), this);
    g_signal_connect(web_view_, "decide-policy", G_CALLBACK(&WpeBridge::on_decide_policy), this);
    g_signal_connect(web_view_, "web-process-terminated", G_CALLBACK(&WpeBridge::on_web_process_terminated), this);

    // Inform WPE of initial viewport geometry and visible/focused state.
    wpe_view_backend_dispatch_set_size(wpe_backend_, width_, height_);
    wpe_view_backend_dispatch_set_device_scale_factor(wpe_backend_, scale_);
    wpe_view_backend_add_activity_state(
        wpe_backend_,
        wpe_view_activity_state_visible |
        wpe_view_activity_state_focused |
        wpe_view_activity_state_in_window);

    initialized_ = true;

    if (!config_.initial_url.empty()) {
        navigate(config_.initial_url);
    }

    return true;
}

void WpeBridge::configure_low_ram_settings(WebKitSettings* settings) {
    GObject* obj = G_OBJECT(settings);

    // Mandatory heavy-feature disables to slash RAM and GPU allocations.
    webkit_settings_set_enable_webgl(settings, FALSE);
    webkit_settings_set_enable_webaudio(settings, FALSE);
    webkit_settings_set_enable_media_stream(settings, FALSE);
    webkit_settings_set_enable_mediasource(settings, FALSE);
    webkit_settings_set_enable_smooth_scrolling(settings, FALSE);
    webkit_settings_set_enable_developer_extras(settings, FALSE);

    // Property-guarded disables for cross-version WPE WebKit 1.1 / 2.0 compatibility.
    set_bool_property_if_supported(obj, "enable-page-cache", FALSE);
    set_bool_property_if_supported(obj, "enable-dns-prefetching", FALSE);
    set_bool_property_if_supported(obj, "enable-hyperlink-auditing", FALSE);
    set_bool_property_if_supported(obj, "enable-java", FALSE);
    set_bool_property_if_supported(obj, "enable-offline-web-application-cache", FALSE);
    set_bool_property_if_supported(obj, "enable-write-console-messages-to-stdout", FALSE);
    set_bool_property_if_supported(obj, "enable-encrypted-media", FALSE);
    set_bool_property_if_supported(obj, "enable-webrtc", FALSE);

    // Disable GPU compositing layers when supported by the installed WPE WebKit build.
#ifdef WEBKIT_HARDWARE_ACCELERATION_POLICY_NEVER
    set_enum_property_if_supported(
        obj,
        "hardware-acceleration-policy",
        static_cast<int>(WEBKIT_HARDWARE_ACCELERATION_POLICY_NEVER));
#else
    // Value 2 corresponds to WEBKIT_HARDWARE_ACCELERATION_POLICY_NEVER in WebKit enums.
    set_enum_property_if_supported(obj, "hardware-acceleration-policy", 2);
#endif
}

void WpeBridge::set_media_mode_enabled(bool enabled, bool reload_page) {
    media_mode_enabled_ = enabled;
    if (!settings_) {
        return;
    }

    GObject* obj = G_OBJECT(settings_);
    const gboolean flag = enabled ? TRUE : FALSE;

    // Only activate heavy media / GPU features on demand after user clicks the toolbar button.
    webkit_settings_set_enable_mediasource(settings_, flag);
    webkit_settings_set_enable_webaudio(settings_, flag);
    webkit_settings_set_enable_webgl(settings_, flag);
    webkit_settings_set_enable_media_stream(settings_, flag);
    set_bool_property_if_supported(obj, "enable-encrypted-media", flag);

#ifdef WEBKIT_HARDWARE_ACCELERATION_POLICY_ON_DEMAND
    const int hw_policy = enabled
        ? static_cast<int>(WEBKIT_HARDWARE_ACCELERATION_POLICY_ON_DEMAND)
        : static_cast<int>(WEBKIT_HARDWARE_ACCELERATION_POLICY_NEVER);
#else
    // 0 = ON_DEMAND, 2 = NEVER in standard WebKit enums.
    const int hw_policy = enabled ? 0 : 2;
#endif
    set_enum_property_if_supported(obj, "hardware-acceleration-policy", hw_policy);

    if (enabled) {
        update_memory_pressure_limit(std::max<uint32_t>(config_.memory_limit_mb, 768u));
        std::fprintf(stderr, "[CrummyHunt] Media/Heavy flags ENABLED on demand (MSE, WebAudio, WebGL, HW on-demand).\n");
    } else {
        update_memory_pressure_limit(std::max<uint32_t>(config_.memory_limit_mb, config_.warn_threshold_mb + 128u));
        std::fprintf(stderr, "[CrummyHunt] Media/Heavy flags DISABLED (restored strict low-RAM defaults).\n");
    }

    if (reload_page && web_view_) {
        webkit_web_view_reload(web_view_);
    }
}

void WpeBridge::update_memory_pressure_limit(uint32_t hard_limit_mb) {
    const uint32_t clamped = std::max<uint32_t>(hard_limit_mb, 96u);
    WebKitMemoryPressureSettings* mem_pressure = webkit_memory_pressure_settings_new();
    webkit_memory_pressure_settings_set_memory_limit(mem_pressure, clamped);
    webkit_memory_pressure_settings_set_conservative_threshold(mem_pressure, 0.55);
    webkit_memory_pressure_settings_set_strict_threshold(mem_pressure, 0.80);
    webkit_memory_pressure_settings_set_kill_threshold(mem_pressure, 0.96);
    webkit_memory_pressure_settings_set_poll_interval(mem_pressure, 10.0);

#if defined(CRUMMY_WPE_API_2)
    webkit_network_session_set_memory_pressure_settings(mem_pressure);
#else
    if (web_context_) {
        WebKitWebsiteDataManager* active_mgr = webkit_web_context_get_website_data_manager(web_context_);
        if (active_mgr) {
            webkit_website_data_manager_set_memory_pressure_settings(mem_pressure);
        }
    }
#endif

    webkit_memory_pressure_settings_free(mem_pressure);
}

void WpeBridge::shutdown() {
    if (shutting_down_) {
        return;
    }
    shutting_down_ = true;

    // Release any held WPE exported EGL images before tearing down the view backend.
    if (exportable_) {
        if (pending_fdo_image_) {
            wpe_view_backend_exportable_fdo_egl_dispatch_release_exported_image(exportable_, pending_fdo_image_);
            pending_fdo_image_ = nullptr;
        }
        if (current_fdo_image_) {
            wpe_view_backend_exportable_fdo_egl_dispatch_release_exported_image(exportable_, current_fdo_image_);
            current_fdo_image_ = nullptr;
        }
        if (pending_legacy_egl_image_ != EGL_NO_IMAGE_KHR) {
            wpe_view_backend_exportable_fdo_egl_dispatch_release_image(exportable_, pending_legacy_egl_image_);
            pending_legacy_egl_image_ = EGL_NO_IMAGE_KHR;
        }
        if (current_legacy_egl_image_ != EGL_NO_IMAGE_KHR) {
            wpe_view_backend_exportable_fdo_egl_dispatch_release_image(exportable_, current_legacy_egl_image_);
            current_legacy_egl_image_ = EGL_NO_IMAGE_KHR;
        }
    }

    if (web_view_) {
        g_signal_handlers_disconnect_by_data(web_view_, this);
        webkit_web_view_stop_loading(web_view_);
        webkit_web_view_terminate_web_process(web_view_);
        g_object_unref(web_view_);
        web_view_ = nullptr;
    }

    if (settings_) {
        g_object_unref(settings_);
        settings_ = nullptr;
    }

#if defined(CRUMMY_WPE_API_2)
    if (network_session_) {
        g_object_unref(network_session_);
        network_session_ = nullptr;
    }
#else
    if (data_manager_) {
        g_object_unref(data_manager_);
        data_manager_ = nullptr;
    }
#endif

    if (web_context_) {
        g_object_unref(web_context_);
        web_context_ = nullptr;
    }

    // Drain pending GLib IPC teardown messages so auxiliary processes receive clean EOF.
    for (int i = 0; i < 16 && g_main_context_pending(nullptr); ++i) {
        g_main_context_iteration(nullptr, FALSE);
    }

    if (exportable_) {
        wpe_view_backend_exportable_fdo_destroy(exportable_);
        exportable_ = nullptr;
        wpe_backend_ = nullptr;
    }

    shm_rgba_buffer_.clear();
    shm_rgba_buffer_.shrink_to_fit();
    initialized_ = false;
}

// -----------------------------------------------------------------------------
// WPEBackend-fdo Frame Export Callbacks
// -----------------------------------------------------------------------------

void WpeBridge::on_export_fdo_egl_image(void* data, struct wpe_fdo_egl_exported_image* image) {
    auto* self = static_cast<WpeBridge*>(data);
    if (self && !self->shutting_down_) {
        self->handle_fdo_egl_image(image);
    }
}

void WpeBridge::on_export_egl_image(void* data, EGLImageKHR image) {
    auto* self = static_cast<WpeBridge*>(data);
    if (self && !self->shutting_down_) {
        self->handle_legacy_egl_image(image);
    }
}

void WpeBridge::on_export_shm_buffer(void* data, struct wpe_fdo_shm_exported_buffer* buffer) {
    auto* self = static_cast<WpeBridge*>(data);
    if (self && !self->shutting_down_) {
        self->handle_shm_buffer(buffer);
    }
}

void WpeBridge::handle_fdo_egl_image(struct wpe_fdo_egl_exported_image* image) {
    if (!image) {
        return;
    }
    // Drop an unconsumed queued frame if WPE produced faster than FLTK redrew.
    if (pending_fdo_image_ && exportable_) {
        wpe_view_backend_exportable_fdo_egl_dispatch_release_exported_image(exportable_, pending_fdo_image_);
    }
    pending_fdo_image_ = image;
    frame_dirty_ = true;
    awaiting_frame_complete_ = true;

    if (callbacks_.on_frame_ready) {
        callbacks_.on_frame_ready();
    }
}

void WpeBridge::handle_legacy_egl_image(EGLImageKHR image) {
    if (image == EGL_NO_IMAGE_KHR) {
        return;
    }
    if (pending_legacy_egl_image_ != EGL_NO_IMAGE_KHR && exportable_) {
        wpe_view_backend_exportable_fdo_egl_dispatch_release_image(exportable_, pending_legacy_egl_image_);
    }
    pending_legacy_egl_image_ = image;
    frame_dirty_ = true;
    awaiting_frame_complete_ = true;

    if (callbacks_.on_frame_ready) {
        callbacks_.on_frame_ready();
    }
}

void WpeBridge::handle_shm_buffer(struct wpe_fdo_shm_exported_buffer* buffer) {
    if (!buffer || !exportable_) {
        return;
    }

#if defined(WPE_FDO_CHECK_VERSION) && WPE_FDO_CHECK_VERSION(1, 10, 0)
    struct wl_shm_buffer* shm = wpe_fdo_shm_exported_buffer_get_shm_buffer(buffer);
    if (shm) {
        wl_shm_buffer_begin_access(shm);

        const int32_t w = wl_shm_buffer_get_width(shm);
        const int32_t h = wl_shm_buffer_get_height(shm);
        const int32_t stride = wl_shm_buffer_get_stride(shm);
        const uint32_t fmt = wl_shm_buffer_get_format(shm);
        const auto* src_bytes = static_cast<const uint8_t*>(wl_shm_buffer_get_data(shm));

        if (w > 0 && h > 0 && src_bytes) {
            shm_width_ = static_cast<uint32_t>(w);
            shm_height_ = static_cast<uint32_t>(h);
            shm_rgba_buffer_.resize(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);

            const bool opaque = (fmt == WL_SHM_FORMAT_XRGB8888);

            // Convert little-endian Wayland ARGB8888/XRGB8888 (bytes: B, G, R, A)
            // to tightly-packed RGBA8888 so glTexImage2D(GL_RGBA) works on all GL/GLES drivers.
            for (int32_t y = 0; y < h; ++y) {
                const uint8_t* src_row = src_bytes + static_cast<size_t>(y) * static_cast<size_t>(stride);
                uint8_t* dst_row = shm_rgba_buffer_.data() + static_cast<size_t>(y) * static_cast<size_t>(w) * 4u;
                for (int32_t x = 0; x < w; ++x) {
                    const size_t si = static_cast<size_t>(x) * 4u;
                    dst_row[si + 0] = src_row[si + 2];            // R
                    dst_row[si + 1] = src_row[si + 1];            // G
                    dst_row[si + 2] = src_row[si + 0];            // B
                    dst_row[si + 3] = opaque ? 0xFFu : src_row[si + 3]; // A
                }
            }

            transport_ = RenderTransport::ShmBuffer;
            frame_dirty_ = true;
            awaiting_frame_complete_ = true;
        }

        wl_shm_buffer_end_access(shm);
    }

    // Release SHM buffer immediately after copying pixels into our upload buffer.
    wpe_view_backend_exportable_fdo_dispatch_release_shm_buffer(exportable_, buffer);

    if (frame_dirty_ && callbacks_.on_frame_ready) {
        callbacks_.on_frame_ready();
    }
#endif
}

EGLImageKHR WpeBridge::acquire_egl_image(uint32_t& out_width, uint32_t& out_height) {
    if (pending_fdo_image_) {
        if (current_fdo_image_ && exportable_) {
            wpe_view_backend_exportable_fdo_egl_dispatch_release_exported_image(exportable_, current_fdo_image_);
        }
        current_fdo_image_ = pending_fdo_image_;
        pending_fdo_image_ = nullptr;
        frame_dirty_ = false;
    }

    if (current_fdo_image_) {
        out_width = wpe_fdo_egl_exported_image_get_width(current_fdo_image_);
        out_height = wpe_fdo_egl_exported_image_get_height(current_fdo_image_);
        return wpe_fdo_egl_exported_image_get_egl_image(current_fdo_image_);
    }

    if (pending_legacy_egl_image_ != EGL_NO_IMAGE_KHR) {
        if (current_legacy_egl_image_ != EGL_NO_IMAGE_KHR && exportable_) {
            wpe_view_backend_exportable_fdo_egl_dispatch_release_image(exportable_, current_legacy_egl_image_);
        }
        current_legacy_egl_image_ = pending_legacy_egl_image_;
        pending_legacy_egl_image_ = EGL_NO_IMAGE_KHR;
        frame_dirty_ = false;
    }

    if (current_legacy_egl_image_ != EGL_NO_IMAGE_KHR) {
        out_width = width_;
        out_height = height_;
        return current_legacy_egl_image_;
    }

    out_width = 0;
    out_height = 0;
    return EGL_NO_IMAGE_KHR;
}

bool WpeBridge::acquire_shm_frame(ShmFrameSnapshot& out_frame) {
    if (shm_rgba_buffer_.empty() || shm_width_ == 0 || shm_height_ == 0) {
        return false;
    }
    out_frame.width = shm_width_;
    out_frame.height = shm_height_;
    out_frame.rgba_pixels = shm_rgba_buffer_.data();
    frame_dirty_ = false;
    return true;
}

void WpeBridge::notify_frame_displayed() {
    if (awaiting_frame_complete_ && exportable_ && !shutting_down_) {
        awaiting_frame_complete_ = false;
        wpe_view_backend_exportable_fdo_dispatch_frame_complete(exportable_);
    }
}

// -----------------------------------------------------------------------------
// Navigation & Geometry
// -----------------------------------------------------------------------------

void WpeBridge::navigate(const std::string& raw_url) {
    if (!web_view_) {
        return;
    }
    const std::string normalized = normalize_url(raw_url);
    webkit_web_view_load_uri(web_view_, normalized.c_str());
}

void WpeBridge::go_back() {
    if (web_view_ && webkit_web_view_can_go_back(web_view_)) {
        webkit_web_view_go_back(web_view_);
    }
}

void WpeBridge::go_forward() {
    if (web_view_ && webkit_web_view_can_go_forward(web_view_)) {
        webkit_web_view_go_forward(web_view_);
    }
}

void WpeBridge::reload() {
    if (!web_view_) {
        return;
    }
    if (is_loading_) {
        webkit_web_view_stop_loading(web_view_);
    } else {
        webkit_web_view_reload(web_view_);
    }
}

void WpeBridge::stop_loading() {
    if (web_view_) {
        webkit_web_view_stop_loading(web_view_);
    }
}

void WpeBridge::resize(uint32_t width, uint32_t height, float device_scale) {
    width = std::max<uint32_t>(width, 1);
    height = std::max<uint32_t>(height, 1);
    device_scale = (device_scale > 0.25f) ? device_scale : 1.0f;

    if (width == width_ && height == height_ && device_scale == scale_) {
        return;
    }

    width_ = width;
    height_ = height;
    scale_ = device_scale;

    if (wpe_backend_) {
        wpe_view_backend_dispatch_set_device_scale_factor(wpe_backend_, scale_);
        wpe_view_backend_dispatch_set_size(wpe_backend_, width_, height_);
    }
}

void WpeBridge::set_focused(bool focused) {
    if (!wpe_backend_) {
        return;
    }
    if (focused) {
        wpe_view_backend_add_activity_state(wpe_backend_, wpe_view_activity_state_focused);
    } else {
        wpe_view_backend_remove_activity_state(wpe_backend_, wpe_view_activity_state_focused);
    }
}

// -----------------------------------------------------------------------------
// Input Forwarding to WPE View Backend
// -----------------------------------------------------------------------------

void WpeBridge::dispatch_pointer_button(int32_t x, int32_t y, uint32_t button, bool pressed, uint32_t modifiers) {
    if (!wpe_backend_) {
        return;
    }
    struct wpe_input_pointer_event ev{};
    ev.type = wpe_input_pointer_event_type_button;
    ev.time = now_ms();
    ev.x = x;
    ev.y = y;
    ev.button = button;
    ev.state = pressed ? 1u : 0u;
    ev.modifiers = modifiers;
    wpe_view_backend_dispatch_pointer_event(wpe_backend_, &ev);
}

void WpeBridge::dispatch_pointer_motion(int32_t x, int32_t y, uint32_t modifiers) {
    if (!wpe_backend_) {
        return;
    }
    struct wpe_input_pointer_event ev{};
    ev.type = wpe_input_pointer_event_type_motion;
    ev.time = now_ms();
    ev.x = x;
    ev.y = y;
    ev.button = 0;
    ev.state = 0;
    ev.modifiers = modifiers;
    wpe_view_backend_dispatch_pointer_event(wpe_backend_, &ev);
}

void WpeBridge::dispatch_axis(int32_t x, int32_t y, uint32_t axis, int32_t value, uint32_t modifiers) {
    if (!wpe_backend_) {
        return;
    }
    struct wpe_input_axis_event ev{};
    ev.type = wpe_input_axis_event_type_motion;
    ev.time = now_ms();
    ev.x = x;
    ev.y = y;
    ev.axis = axis;
    ev.value = value;
    ev.modifiers = modifiers;
    wpe_view_backend_dispatch_axis_event(wpe_backend_, &ev);
}

void WpeBridge::dispatch_key(uint32_t keysym, uint32_t hardware_keycode, bool pressed, uint32_t modifiers) {
    if (!wpe_backend_ || keysym == 0) {
        return;
    }
    struct wpe_input_keyboard_event ev{};
    ev.time = now_ms();
    ev.key_code = keysym;
    ev.hardware_key_code = hardware_keycode;
    ev.pressed = pressed;
    ev.modifiers = modifiers;
    wpe_view_backend_dispatch_keyboard_event(wpe_backend_, &ev);
}

// -----------------------------------------------------------------------------
// WebKit GObject Signal Handlers
// -----------------------------------------------------------------------------

void WpeBridge::emit_nav_state() {
    if (callbacks_.on_nav_state_changed && web_view_) {
        callbacks_.on_nav_state_changed(
            webkit_web_view_can_go_back(web_view_) != FALSE,
            webkit_web_view_can_go_forward(web_view_) != FALSE);
    }
}

void WpeBridge::on_load_changed(WebKitWebView* view, WebKitLoadEvent event, gpointer user_data) {
    auto* self = static_cast<WpeBridge*>(user_data);
    if (!self || self->shutting_down_) {
        return;
    }

    switch (event) {
        case WEBKIT_LOAD_STARTED:
        case WEBKIT_LOAD_REDIRECTED:
        case WEBKIT_LOAD_COMMITTED:
            self->is_loading_ = true;
            break;
        case WEBKIT_LOAD_FINISHED:
            self->is_loading_ = false;
            break;
    }

    if (self->callbacks_.on_load_progress) {
        const double progress = self->is_loading_
            ? webkit_web_view_get_estimated_load_progress(view)
            : 1.0;
        self->callbacks_.on_load_progress(self->is_loading_, progress);
    }
    self->emit_nav_state();
}

void WpeBridge::on_notify_uri(GObject* object, GParamSpec* /*pspec*/, gpointer user_data) {
    auto* self = static_cast<WpeBridge*>(user_data);
    if (!self || self->shutting_down_) {
        return;
    }
    const char* uri = webkit_web_view_get_uri(WEBKIT_WEB_VIEW(object));
    if (uri && self->callbacks_.on_uri_changed) {
        self->callbacks_.on_uri_changed(uri);
    }
    self->emit_nav_state();
}

void WpeBridge::on_notify_title(GObject* object, GParamSpec* /*pspec*/, gpointer user_data) {
    auto* self = static_cast<WpeBridge*>(user_data);
    if (!self || self->shutting_down_) {
        return;
    }
    const char* title = webkit_web_view_get_title(WEBKIT_WEB_VIEW(object));
    if (self->callbacks_.on_title_changed) {
        self->callbacks_.on_title_changed(title ? title : "");
    }
}

void WpeBridge::on_notify_progress(GObject* object, GParamSpec* /*pspec*/, gpointer user_data) {
    auto* self = static_cast<WpeBridge*>(user_data);
    if (!self || self->shutting_down_) {
        return;
    }
    if (self->callbacks_.on_load_progress) {
        const double progress = webkit_web_view_get_estimated_load_progress(WEBKIT_WEB_VIEW(object));
        self->callbacks_.on_load_progress(self->is_loading_, progress);
    }
}

gboolean WpeBridge::on_decide_policy(WebKitWebView* view,
                                     WebKitPolicyDecision* decision,
                                     WebKitPolicyDecisionType type,
                                     gpointer user_data) {
    auto* self = static_cast<WpeBridge*>(user_data);
    if (!self || self->shutting_down_) {
        return FALSE;
    }

    // Intercept target="_blank" / window.open() links and load them inside our single WebKitWebView
    // so CrummyHunt never spawns extra WebKitWebProcess instances or popup windows.
    if (type == WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) {
        auto* nav_decision = WEBKIT_NAVIGATION_POLICY_DECISION(decision);
        WebKitNavigationAction* action = webkit_navigation_policy_decision_get_navigation_action(nav_decision);
        if (action) {
            WebKitURIRequest* req = webkit_navigation_action_get_request(action);
            const char* uri = req ? webkit_uri_request_get_uri(req) : nullptr;
            if (uri && uri[0] != '\0') {
                webkit_web_view_load_uri(view, uri);
            }
        }
        webkit_policy_decision_ignore(decision);
        return TRUE;
    }

    return FALSE;
}

void WpeBridge::on_web_process_terminated(WebKitWebView* view,
                                          WebKitWebProcessTerminationReason reason,
                                          gpointer user_data) {
    auto* self = static_cast<WpeBridge*>(user_data);
    if (!self || self->shutting_down_) {
        return;
    }

    const char* reason_str = "unknown";
    switch (reason) {
        case WEBKIT_WEB_PROCESS_CRASHED:
            reason_str = "crashed";
            break;
        case WEBKIT_WEB_PROCESS_EXCEEDED_MEMORY_LIMIT:
            reason_str = "exceeded memory limit";
            break;
        default:
            reason_str = "terminated by API";
            break;
    }

    std::fprintf(stderr, "[CrummyHunt] WebKitWebProcess terminated (%s). Reloading cleanly.\n", reason_str);
    const char* uri = webkit_web_view_get_uri(view);
    if (uri && uri[0] != '\0') {
        webkit_web_view_load_uri(view, uri);
    }
}

} // namespace crummy
