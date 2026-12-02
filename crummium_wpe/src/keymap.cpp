// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#include "keymap.hpp"

#include <FL/Enumerations.H>
#include <xkbcommon/xkbcommon-keysyms.h>

namespace crummy {

KeyMapper::KeyMapper() {
    xkb_ctx_ = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (!xkb_ctx_) {
        return;
    }

    struct xkb_rule_names names{};
    names.rules = "evdev";
    names.model = "pc105";
    names.layout = "us";
    names.variant = nullptr;
    names.options = nullptr;

    xkb_keymap_ = xkb_keymap_new_from_names(xkb_ctx_, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);
    if (!xkb_keymap_) {
        return;
    }

    const xkb_keycode_t min_kc = xkb_keymap_min_keycode(xkb_keymap_);
    const xkb_keycode_t max_kc = xkb_keymap_max_keycode(xkb_keymap_);

    for (xkb_keycode_t kc = min_kc; kc <= max_kc; ++kc) {
        const xkb_layout_index_t num_layouts = xkb_keymap_num_layouts_for_key(xkb_keymap_, kc);
        if (num_layouts == 0) {
            continue;
        }
        const xkb_level_index_t num_levels = xkb_keymap_num_levels_for_key(xkb_keymap_, kc, 0);
        for (xkb_level_index_t level = 0; level < num_levels; ++level) {
            const xkb_keysym_t* syms = nullptr;
            const int count = xkb_keymap_key_get_syms_by_level(xkb_keymap_, kc, 0, level, &syms);
            for (int i = 0; i < count; ++i) {
                if (syms[i] != XKB_KEY_NoSymbol && keysym_to_keycode_.find(syms[i]) == keysym_to_keycode_.end()) {
                    keysym_to_keycode_.emplace(static_cast<uint32_t>(syms[i]), static_cast<uint32_t>(kc));
                }
            }
        }
    }
}

KeyMapper::~KeyMapper() {
    if (xkb_keymap_) {
        xkb_keymap_unref(xkb_keymap_);
        xkb_keymap_ = nullptr;
    }
    if (xkb_ctx_) {
        xkb_context_unref(xkb_ctx_);
        xkb_ctx_ = nullptr;
    }
}

uint32_t KeyMapper::fltk_state_to_wpe_modifiers(int fltk_state) {
    uint32_t mods = 0;
    if (fltk_state & FL_SHIFT)   mods |= wpe_input_modifier_shift;
    if (fltk_state & FL_CTRL)    mods |= wpe_input_modifier_control;
    if (fltk_state & FL_ALT)     mods |= wpe_input_modifier_alt;
    if (fltk_state & FL_META)    mods |= wpe_input_modifier_meta;
    if (fltk_state & FL_BUTTON1) mods |= wpe_input_pointer_modifier_button1;
    if (fltk_state & FL_BUTTON2) mods |= wpe_input_pointer_modifier_button2;
    if (fltk_state & FL_BUTTON3) mods |= wpe_input_pointer_modifier_button3;
    return mods;
}

uint32_t KeyMapper::fltk_button_to_wpe_button(int fltk_button) {
    switch (fltk_button) {
        case FL_LEFT_MOUSE:   return 1;
        case FL_MIDDLE_MOUSE: return 2;
        case FL_RIGHT_MOUSE:  return 3;
        default:              return static_cast<uint32_t>(fltk_button);
    }
}

uint32_t KeyMapper::decode_utf8_first_codepoint(const char* text, int len) {
    if (!text || len <= 0) {
        return 0;
    }
    const auto* s = reinterpret_cast<const unsigned char*>(text);
    const unsigned char c0 = s[0];
    if (c0 < 0x80) {
        return c0;
    }
    if ((c0 & 0xE0) == 0xC0 && len >= 2) {
        return ((c0 & 0x1Fu) << 6) | (s[1] & 0x3Fu);
    }
    if ((c0 & 0xF0) == 0xE0 && len >= 3) {
        return ((c0 & 0x0Fu) << 12) | ((s[1] & 0x3Fu) << 6) | (s[2] & 0x3Fu);
    }
    if ((c0 & 0xF8) == 0xF0 && len >= 4) {
        return ((c0 & 0x07u) << 18) | ((s[1] & 0x3Fu) << 12) | ((s[2] & 0x3Fu) << 6) | (s[3] & 0x3Fu);
    }
    return 0;
}

uint32_t KeyMapper::lookup_hardware_keycode(uint32_t keysym) const {
    auto it = keysym_to_keycode_.find(keysym);
    if (it != keysym_to_keycode_.end()) {
        return it->second;
    }
    // Try lowercase variant if shifted keysym was not directly indexed.
    const xkb_keysym_t lower = xkb_keysym_to_lower(static_cast<xkb_keysym_t>(keysym));
    if (lower != keysym) {
        auto it_lower = keysym_to_keycode_.find(static_cast<uint32_t>(lower));
        if (it_lower != keysym_to_keycode_.end()) {
            return it_lower->second;
        }
    }
    return 0;
}

TranslatedKey KeyMapper::translate(int fltk_key, const char* fltk_text, int fltk_text_len, int fltk_state) const {
    TranslatedKey out{};
    out.modifiers = fltk_state_to_wpe_modifiers(fltk_state);

    uint32_t keysym = XKB_KEY_NoSymbol;

    // 1. Special navigation, editing, and modifier keys.
    switch (fltk_key) {
        case FL_BackSpace:   keysym = XKB_KEY_BackSpace; break;
        case FL_Tab:         keysym = (fltk_state & FL_SHIFT) ? XKB_KEY_ISO_Left_Tab : XKB_KEY_Tab; break;
        case FL_Enter:       keysym = XKB_KEY_Return; break;
        case FL_KP_Enter:    keysym = XKB_KEY_KP_Enter; break;
        case FL_Escape:      keysym = XKB_KEY_Escape; break;
        case FL_Home:        keysym = XKB_KEY_Home; break;
        case FL_Left:        keysym = XKB_KEY_Left; break;
        case FL_Up:          keysym = XKB_KEY_Up; break;
        case FL_Right:       keysym = XKB_KEY_Right; break;
        case FL_Down:        keysym = XKB_KEY_Down; break;
        case FL_Page_Up:     keysym = XKB_KEY_Page_Up; break;
        case FL_Page_Down:   keysym = XKB_KEY_Page_Down; break;
        case FL_End:         keysym = XKB_KEY_End; break;
        case FL_Insert:      keysym = XKB_KEY_Insert; break;
        case FL_Delete:      keysym = XKB_KEY_Delete; break;
        case FL_Pause:       keysym = XKB_KEY_Pause; break;
        case FL_Print:       keysym = XKB_KEY_Print; break;
        case FL_Menu:        keysym = XKB_KEY_Menu; break;
        case FL_Shift_L:     keysym = XKB_KEY_Shift_L; break;
        case FL_Shift_R:     keysym = XKB_KEY_Shift_R; break;
        case FL_Control_L:   keysym = XKB_KEY_Control_L; break;
        case FL_Control_R:   keysym = XKB_KEY_Control_R; break;
        case FL_Alt_L:       keysym = XKB_KEY_Alt_L; break;
        case FL_Alt_R:       keysym = XKB_KEY_Alt_R; break;
        case FL_Meta_L:      keysym = XKB_KEY_Super_L; break;
        case FL_Meta_R:      keysym = XKB_KEY_Super_R; break;
        case FL_Caps_Lock:   keysym = XKB_KEY_Caps_Lock; break;
        case FL_Num_Lock:    keysym = XKB_KEY_Num_Lock; break;
        case FL_Scroll_Lock: keysym = XKB_KEY_Scroll_Lock; break;
        default: break;
    }

    // 2. Function keys F1..F12.
    if (keysym == XKB_KEY_NoSymbol && fltk_key >= (FL_F + 1) && fltk_key <= (FL_F + 12)) {
        keysym = static_cast<uint32_t>(XKB_KEY_F1 + (fltk_key - (FL_F + 1)));
    }

    // 3. Keypad digits / operators.
    if (keysym == XKB_KEY_NoSymbol && fltk_key >= FL_KP && fltk_key <= FL_KP_Last) {
        const int kp_char = fltk_key - FL_KP;
        if (kp_char >= '0' && kp_char <= '9') {
            keysym = static_cast<uint32_t>(XKB_KEY_KP_0 + (kp_char - '0'));
        } else if (kp_char == '+') {
            keysym = XKB_KEY_KP_Add;
        } else if (kp_char == '-') {
            keysym = XKB_KEY_KP_Subtract;
        } else if (kp_char == '*') {
            keysym = XKB_KEY_KP_Multiply;
        } else if (kp_char == '/') {
            keysym = XKB_KEY_KP_Divide;
        } else if (kp_char == '.') {
            keysym = XKB_KEY_KP_Decimal;
        }
    }

    // 4. Printable UTF-8 character from FLTK text buffer (respects Shift / keyboard layout).
    if (keysym == XKB_KEY_NoSymbol && fltk_text && fltk_text_len > 0) {
        const uint32_t cp = decode_utf8_first_codepoint(fltk_text, fltk_text_len);
        // Ignore raw ASCII control characters produced when Ctrl is held (e.g., Ctrl+C -> 0x03).
        if (cp >= 0x20) {
            keysym = static_cast<uint32_t>(xkb_utf32_to_keysym(cp));
        }
    }

    // 5. Fallback for Ctrl/Alt shortcuts (e.g., Ctrl+A, Ctrl+C, Ctrl+V) where event_text is a control byte.
    if (keysym == XKB_KEY_NoSymbol && fltk_key >= 0x20 && fltk_key <= 0x7E) {
        uint32_t cp = static_cast<uint32_t>(fltk_key);
        if ((fltk_state & FL_SHIFT) && cp >= 'a' && cp <= 'z') {
            cp = cp - 'a' + 'A';
        }
        keysym = static_cast<uint32_t>(xkb_utf32_to_keysym(cp));
    }

    out.keysym = keysym;
    out.hardware_keycode = lookup_hardware_keycode(keysym);
    return out;
}

} // namespace crummy
