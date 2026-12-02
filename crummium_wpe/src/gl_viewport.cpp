// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#include "gl_viewport.hpp"

#include <algorithm>
#include <cstdio>

#include <dlfcn.h>
#include <FL/Fl.H>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

namespace crummy {

CrummyGlViewport::CrummyGlViewport(int x, int y, int w, int h, WpeBridge* bridge, ViewportShortcuts shortcuts)
    : Fl_Gl_Window(x, y, w, h),
      bridge_(bridge),
      shortcuts_(std::move(shortcuts)) {
    mode(FL_RGB | FL_DOUBLE | FL_DEPTH);
    end();
}

CrummyGlViewport::~CrummyGlViewport() {
    release_gl_resources();
}

float CrummyGlViewport::current_scale() const {
#if (FL_MAJOR_VERSION > 1) || (FL_MAJOR_VERSION == 1 && FL_MINOR_VERSION >= 4) || \
    (FL_MAJOR_VERSION == 1 && FL_MINOR_VERSION == 3 && FL_PATCH_VERSION >= 4)
    const float s = pixels_per_unit();
    return (s > 0.25f) ? s : 1.0f;
#else
    return 1.0f;
#endif
}

int CrummyGlViewport::current_pixel_w() const {
#if (FL_MAJOR_VERSION > 1) || (FL_MAJOR_VERSION == 1 && FL_MINOR_VERSION >= 4) || \
    (FL_MAJOR_VERSION == 1 && FL_MINOR_VERSION == 3 && FL_PATCH_VERSION >= 4)
    return std::max(pixel_w(), 1);
#else
    return std::max(w(), 1);
#endif
}

int CrummyGlViewport::current_pixel_h() const {
#if (FL_MAJOR_VERSION > 1) || (FL_MAJOR_VERSION == 1 && FL_MINOR_VERSION >= 4) || \
    (FL_MAJOR_VERSION == 1 && FL_MINOR_VERSION == 3 && FL_PATCH_VERSION >= 4)
    return std::max(pixel_h(), 1);
#else
    return std::max(h(), 1);
#endif
}

void CrummyGlViewport::release_gl_resources() {
    if (texture_id_ != 0 && shown()) {
        make_current();
        glDeleteTextures(1, &texture_id_);
        texture_id_ = 0;
    }
    gl_initialized_ = false;
    has_texture_content_ = false;
    uploaded_shm_w_ = 0;
    uploaded_shm_h_ = 0;
}

void CrummyGlViewport::ensure_gl_initialized() {
    if (gl_initialized_) {
        return;
    }

    glGenTextures(1, &texture_id_);
    glBindTexture(GL_TEXTURE_2D, texture_id_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    // Resolve glEGLImageTargetTexture2DOES dynamically so desktop GL and GLES headers never collide.
    auto proc = eglGetProcAddress("glEGLImageTargetTexture2DOES");
    if (proc) {
        gl_egl_image_target_tex_2d_ = reinterpret_cast<EglImageTargetTexture2DFn>(proc);
    } else {
        void* sym = dlsym(RTLD_DEFAULT, "glEGLImageTargetTexture2DOES");
        if (sym) {
            gl_egl_image_target_tex_2d_ = reinterpret_cast<EglImageTargetTexture2DFn>(sym);
        }
    }

    gl_initialized_ = true;
}

void CrummyGlViewport::ensure_bridge_initialized() {
    if (bridge_init_attempted_ || !bridge_) {
        return;
    }
    bridge_init_attempted_ = true;

    // On Wayland (FLTK 1.4) or EGL-backed X11, Fl_Gl_Window's active context exposes a live EGLDisplay.
    // On classic X11/XLibre GLX, eglGetCurrentDisplay() returns EGL_NO_DISPLAY, automatically
    // engaging WPEBackend-fdo's SHM buffer export path with zero display-server-specific code in the UI.
    EGLDisplay active_display = EGL_NO_DISPLAY;
    if (gl_egl_image_target_tex_2d_ != nullptr) {
        active_display = eglGetCurrentDisplay();
    }

    if (!bridge_->initialize(active_display)) {
        std::fprintf(stderr, "[CrummyHunt] Fatal: WpeBridge initialization failed.\n");
        return;
    }

    bridge_->resize(
        static_cast<uint32_t>(std::max(w(), 1)),
        static_cast<uint32_t>(std::max(h(), 1)),
        current_scale());
}

void CrummyGlViewport::upload_latest_frame() {
    if (!bridge_ || !bridge_->is_initialized() || texture_id_ == 0) {
        return;
    }

    if (bridge_->transport() == RenderTransport::EglImage && gl_egl_image_target_tex_2d_) {
        uint32_t img_w = 0;
        uint32_t img_h = 0;
        EGLImageKHR image = bridge_->acquire_egl_image(img_w, img_h);
        if (image != EGL_NO_IMAGE_KHR) {
            glBindTexture(GL_TEXTURE_2D, texture_id_);
            gl_egl_image_target_tex_2d_(GL_TEXTURE_2D, static_cast<GLeglImageOES>(image));
            glBindTexture(GL_TEXTURE_2D, 0);
            has_texture_content_ = true;
        }
        return;
    }

    if (bridge_->transport() == RenderTransport::ShmBuffer) {
        if (!bridge_->has_pending_frame() && has_texture_content_) {
            return;
        }
        ShmFrameSnapshot snap{};
        if (bridge_->acquire_shm_frame(snap) && snap.rgba_pixels) {
            glBindTexture(GL_TEXTURE_2D, texture_id_);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            if (snap.width != uploaded_shm_w_ || snap.height != uploaded_shm_h_) {
                glTexImage2D(
                    GL_TEXTURE_2D,
                    0,
                    GL_RGBA,
                    static_cast<GLsizei>(snap.width),
                    static_cast<GLsizei>(snap.height),
                    0,
                    GL_RGBA,
                    GL_UNSIGNED_BYTE,
                    snap.rgba_pixels);
                uploaded_shm_w_ = snap.width;
                uploaded_shm_h_ = snap.height;
            } else {
                glTexSubImage2D(
                    GL_TEXTURE_2D,
                    0,
                    0,
                    0,
                    static_cast<GLsizei>(snap.width),
                    static_cast<GLsizei>(snap.height),
                    GL_RGBA,
                    GL_UNSIGNED_BYTE,
                    snap.rgba_pixels);
            }
            glBindTexture(GL_TEXTURE_2D, 0);
            has_texture_content_ = true;
        }
    }
}

void CrummyGlViewport::draw_textured_quad() {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture_id_);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    // Top-left UV (0,0) maps to top-left orthographic coordinate (0,0).
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, 0.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(1.0f, 0.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(1.0f, 1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, 1.0f);
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
}

void CrummyGlViewport::draw() {
    ensure_gl_initialized();
    ensure_bridge_initialized();

    if (!valid()) {
        glViewport(0, 0, current_pixel_w(), current_pixel_h());
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0.0, 1.0, 1.0, 0.0, -1.0, 1.0);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);
        glDisable(GL_BLEND);
    }

    glClearColor(0.09f, 0.10f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    upload_latest_frame();

    if (has_texture_content_) {
        draw_textured_quad();
    }

    if (bridge_ && bridge_->is_initialized()) {
        bridge_->notify_frame_displayed();
    }
}

void CrummyGlViewport::resize(int x, int y, int w, int h) {
    Fl_Gl_Window::resize(x, y, w, h);
    if (bridge_ && bridge_->is_initialized()) {
        bridge_->resize(
            static_cast<uint32_t>(std::max(w, 1)),
            static_cast<uint32_t>(std::max(h, 1)),
            current_scale());
    }
}

int CrummyGlViewport::handle(int event) {
    if (!bridge_ || !bridge_->is_initialized()) {
        return Fl_Gl_Window::handle(event);
    }

    const int32_t mx = Fl::event_x();
    const int32_t my = Fl::event_y();
    const uint32_t mods = KeyMapper::fltk_state_to_wpe_modifiers(Fl::event_state());

    switch (event) {
        case FL_ENTER:
            return 1;

        case FL_LEAVE:
            return 1;

        case FL_FOCUS:
            bridge_->set_focused(true);
            return 1;

        case FL_UNFOCUS:
            bridge_->set_focused(false);
            return 1;

        case FL_PUSH: {
            Fl::focus(this);
            bridge_->set_focused(true);
            const uint32_t btn = KeyMapper::fltk_button_to_wpe_button(Fl::event_button());
            bridge_->dispatch_pointer_button(mx, my, btn, true, mods);
            return 1;
        }

        case FL_RELEASE: {
            const uint32_t btn = KeyMapper::fltk_button_to_wpe_button(Fl::event_button());
            bridge_->dispatch_pointer_button(mx, my, btn, false, mods);
            return 1;
        }

        case FL_MOVE:
        case FL_DRAG:
            bridge_->dispatch_pointer_motion(mx, my, mods);
            return 1;

        case FL_MOUSEWHEEL: {
            const int dx = Fl::event_dx();
            const int dy = Fl::event_dy();
            // WPE axis convention: axis 0 = vertical (negative scrolls down), axis 1 = horizontal.
            if (dy != 0) {
                bridge_->dispatch_axis(mx, my, 0, -dy * 30, mods);
            }
            if (dx != 0) {
                bridge_->dispatch_axis(mx, my, 1, -dx * 30, mods);
            }
            return 1;
        }

        case FL_KEYDOWN: {
            const int key = Fl::event_key();
            const int state = Fl::event_state();

            // Minimal browser shell shortcuts handled before forwarding to WPE.
            if ((state & FL_CTRL) && (key == 'l' || key == 'L')) {
                if (shortcuts_.on_focus_url_bar) shortcuts_.on_focus_url_bar();
                return 1;
            }
            if ((state & FL_CTRL) && (key == 'r' || key == 'R')) {
                if (shortcuts_.on_reload) shortcuts_.on_reload();
                return 1;
            }
            if (key == (FL_F + 5)) {
                if (shortcuts_.on_reload) shortcuts_.on_reload();
                return 1;
            }
            if ((state & FL_ALT) && key == FL_Left) {
                if (shortcuts_.on_navigate_back) shortcuts_.on_navigate_back();
                return 1;
            }
            if ((state & FL_ALT) && key == FL_Right) {
                if (shortcuts_.on_navigate_forward) shortcuts_.on_navigate_forward();
                return 1;
            }
            if ((state & FL_CTRL) && (key == 'q' || key == 'Q')) {
                if (shortcuts_.on_quit) shortcuts_.on_quit();
                return 1;
            }

            const TranslatedKey tk = key_mapper_.translate(key, Fl::event_text(), Fl::event_length(), state);
            bridge_->dispatch_key(tk.keysym, tk.hardware_keycode, true, tk.modifiers);
            return 1;
        }

        case FL_KEYUP: {
            const TranslatedKey tk = key_mapper_.translate(
                Fl::event_key(), Fl::event_text(), Fl::event_length(), Fl::event_state());
            bridge_->dispatch_key(tk.keysym, tk.hardware_keycode, false, tk.modifiers);
            return 1;
        }

        default:
            return Fl_Gl_Window::handle(event);
    }
}

} // namespace crummy
