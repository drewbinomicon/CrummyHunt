#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

set -euo pipefail

echo "[CrummyHunt] Detecting Ubuntu / Debian / Armbian development packages..."

sudo apt-get update

# Prefer WPE WebKit 2.0 on Ubuntu 24.04+ / Debian 13+, fall back cleanly to 1.1 on Ubuntu 22.04 / Debian 12.
if apt-cache show libwpewebkit-2.0-dev >/dev/null 2>&1; then
    WPEWEBKIT_PKG="libwpewebkit-2.0-dev"
else
    WPEWEBKIT_PKG="libwpewebkit-1.1-dev"
fi

# Prefer FLTK 1.4 (native Wayland + X11 support) if available, otherwise FLTK 1.3.
if apt-cache show libfltk1.4-dev >/dev/null 2>&1; then
    FLTK_PKG="libfltk1.4-dev"
else
    FLTK_PKG="libfltk1.3-dev"
fi

echo "[CrummyHunt] Installing: ${FLTK_PKG} ${WPEWEBKIT_PKG} + WPE/EGL/GL/XKB dev libs..."

sudo apt-get install -y \
    build-essential \
    cmake \
    pkg-config \
    "${FLTK_PKG}" \
    "${WPEWEBKIT_PKG}" \
    libwpe-1.0-dev \
    libwpebackend-fdo-1.0-dev \
    libegl-dev \
    libgles2-mesa-dev \
    libgl-dev \
    libglib2.0-dev \
    libxkbcommon-dev \
    libwayland-dev

echo "[CrummyHunt] Configuring and compiling crummium_wpe..."
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"

echo "[CrummyHunt] Done! Run with: ./build/crummium_wpe https://lite.duckduckgo.com/lite/"
