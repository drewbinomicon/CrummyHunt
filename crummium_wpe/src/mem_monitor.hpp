// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#pragma once

#include <cstdint>

namespace crummy {

struct MemorySample {
    uint32_t total_rss_mb = 0;
    uint32_t self_rss_mb = 0;
    uint32_t children_rss_mb = 0;
    uint32_t process_count = 1;
};

// Reads live resident memory (RSS) in MiB for the current CrummyHunt process
// plus all descendant subprocesses (WPEWebProcess, WPENetworkProcess, etc.)
// directly from Linux /proc without spawning external commands.
MemorySample read_process_tree_rss_mb();

} // namespace crummy
