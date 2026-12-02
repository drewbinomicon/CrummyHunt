// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#pragma once

#include <cstdint>
#include <unordered_map>

#include <wpe/wpe.h>
#include <xkbcommon/xkbcommon.h>

namespace crummy {

struct TranslatedKey {
    uint32_t keysym = XKB_KEY_NoSymbol;
    uint32_t hardware_keycode = 0;
    uint32_t modifiers = 0;
};

// Maps FLTK key events and modifier bitmasks to WPE XKB keysyms and evdev+8 hardware keycodes.
class KeyMapper {
public:
    KeyMapper();
    ~KeyMapper();

    KeyMapper(const KeyMapper&) = delete;
    KeyMapper& operator=(const KeyMapper&) = delete;

    // Convert FLTK Fl::event_state() bitmask to WPE modifier flags.
    static uint32_t fltk_state_to_wpe_modifiers(int fltk_state);

    // Convert FLTK button index (FL_LEFT_MOUSE=1, FL_MIDDLE_MOUSE=2, FL_RIGHT_MOUSE=3)
    // to WPE pointer button code.
    static uint32_t fltk_button_to_wpe_button(int fltk_button);

    // Translate FLTK key code + UTF-8 text + modifier state into a WPE keyboard event payload.
    TranslatedKey translate(int fltk_key, const char* fltk_text, int fltk_text_len, int fltk_state) const;

private:
    uint32_t lookup_hardware_keycode(uint32_t keysym) const;
    static uint32_t decode_utf8_first_codepoint(const char* text, int len);

    struct xkb_context* xkb_ctx_ = nullptr;
    struct xkb_keymap* xkb_keymap_ = nullptr;
    std::unordered_map<uint32_t, uint32_t> keysym_to_keycode_;
};

} // namespace crummy
