// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

#include "mem_monitor.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <dirent.h>
#include <unistd.h>

namespace crummy {

namespace {

bool is_numeric_name(const char* name) {
    if (!name || name[0] == '\0') {
        return false;
    }
    for (const char* p = name; *p; ++p) {
        if (!std::isdigit(static_cast<unsigned char>(*p))) {
            return false;
        }
    }
    return true;
}

// Parses parent PID (ppid) from /proc/<pid>/stat, safely skipping comm names containing spaces or ')'.
bool read_ppid(pid_t pid, pid_t& out_ppid) {
    char path[64];
    std::snprintf(path, sizeof(path), "/proc/%d/stat", static_cast<int>(pid));
    FILE* fp = std::fopen(path, "r");
    if (!fp) {
        return false;
    }

    char buf[512];
    const size_t n = std::fread(buf, 1, sizeof(buf) - 1, fp);
    std::fclose(fp);
    if (n == 0) {
        return false;
    }
    buf[n] = '\0';

    const char* rparen = std::strrchr(buf, ')');
    if (!rparen || rparen[1] == '\0') {
        return false;
    }

    char state = 0;
    int ppid_val = 0;
    if (std::sscanf(rparen + 2, "%c %d", &state, &ppid_val) != 2) {
        return false;
    }

    out_ppid = static_cast<pid_t>(ppid_val);
    return true;
}

// Reads resident set size (RSS) in bytes from /proc/<pid>/statm.
uint64_t read_pid_rss_bytes(pid_t pid, uint64_t page_size) {
    char path[64];
    std::snprintf(path, sizeof(path), "/proc/%d/statm", static_cast<int>(pid));
    FILE* fp = std::fopen(path, "r");
    if (!fp) {
        return 0;
    }

    unsigned long total_pages = 0;
    unsigned long rss_pages = 0;
    const int parsed = std::fscanf(fp, "%lu %lu", &total_pages, &rss_pages);
    std::fclose(fp);

    if (parsed != 2) {
        return 0;
    }
    return static_cast<uint64_t>(rss_pages) * page_size;
}

} // namespace

MemorySample read_process_tree_rss_mb() {
    MemorySample sample{};
    const pid_t self_pid = getpid();
    const long ps = sysconf(_SC_PAGESIZE);
    const uint64_t page_size = (ps > 0) ? static_cast<uint64_t>(ps) : 4096u;

    std::unordered_map<pid_t, std::vector<pid_t>> children_map;

    DIR* proc_dir = opendir("/proc");
    if (proc_dir) {
        while (struct dirent* entry = readdir(proc_dir)) {
            if (!is_numeric_name(entry->d_name)) {
                continue;
            }
            const pid_t pid = static_cast<pid_t>(std::atoi(entry->d_name));
            pid_t ppid = 0;
            if (read_ppid(pid, ppid)) {
                children_map[ppid].push_back(pid);
            }
        }
        closedir(proc_dir);
    }

    // BFS from self_pid to collect all live descendants (WPEWebProcess, WPENetworkProcess, sandbox children).
    std::vector<pid_t> queue;
    std::unordered_set<pid_t> visited;
    queue.push_back(self_pid);
    visited.insert(self_pid);

    uint64_t self_bytes = 0;
    uint64_t child_bytes = 0;

    for (size_t idx = 0; idx < queue.size(); ++idx) {
        const pid_t pid = queue[idx];
        const uint64_t bytes = read_pid_rss_bytes(pid, page_size);
        if (pid == self_pid) {
            self_bytes += bytes;
        } else {
            child_bytes += bytes;
        }

        auto it = children_map.find(pid);
        if (it != children_map.end()) {
            for (pid_t child : it->second) {
                if (visited.insert(child).second) {
                    queue.push_back(child);
                }
            }
        }
    }

    constexpr uint64_t kBytesPerMiB = 1024u * 1024u;
    sample.self_rss_mb = static_cast<uint32_t>(self_bytes / kBytesPerMiB);
    sample.children_rss_mb = static_cast<uint32_t>(child_bytes / kBytesPerMiB);
    sample.total_rss_mb = static_cast<uint32_t>((self_bytes + child_bytes) / kBytesPerMiB);
    sample.process_count = static_cast<uint32_t>(visited.size());
    return sample;
}

} // namespace crummy
