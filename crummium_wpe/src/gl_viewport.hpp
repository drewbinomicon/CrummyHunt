// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#pragma once

#include <cstdint>
#include <functional>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <FL/Fl_Gl_Window.H>
#include <FL/gl.h>

#include "keymap.hpp"
#include "wpe_bridge.hpp"

namespace crummy {

using EglImageTargetTexture2DFn = void (*)(GLenum target, GLeglImageOES image);

struct ViewportShortcuts {
    std::function<void()> on_focus_url_bar;
    std::function<void()> on_navigate_back;
    std::function<void()> on_navigate_forward;
    std::function<void()> on_reload;
    std::function<void()> on_quit;
};

// Display-server-agnostic FLTK OpenGL viewport that composites frames exported by WPE WebKit
// and forwards mouse, scroll, keyboard, focus, and resize events back to WPE.
class CrummyGlViewport : public Fl_Gl_Window {
public:
    CrummyGlViewport(int x, int y, int w, int h, WpeBridge* bridge, ViewportShortcuts shortcuts);
    ~CrummyGlViewport() override;

    CrummyGlViewport(const CrummyGlViewport&) = delete;
    CrummyGlViewport& operator=(const CrummyGlViewport&) = delete;

    void release_gl_resources();

protected:
    void draw() override;
    void resize(int x, int y, int w, int h) override;
    int handle(int event) override;

private:
    float current_scale() const;
    int current_pixel_w() const;
    int current_pixel_h() const;

    void ensure_gl_initialized();
    void ensure_bridge_initialized();
    void upload_latest_frame();
    void draw_textured_quad();

    WpeBridge* bridge_ = nullptr;
    ViewportShortcuts shortcuts_;
    KeyMapper key_mapper_;

    bool gl_initialized_ = false;
    bool bridge_init_attempted_ = false;
    bool has_texture_content_ = false;

    GLuint texture_id_ = 0;
    uint32_t uploaded_shm_w_ = 0;
    uint32_t uploaded_shm_h_ = 0;

    EglImageTargetTexture2DFn gl_egl_image_target_tex_2d_ = nullptr;
};

} // namespace crummy
