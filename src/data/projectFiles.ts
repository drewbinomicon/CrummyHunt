import cmakeRaw from '../../crummium_wpe/CMakeLists.txt?raw';
import readmeRaw from '../../crummium_wpe/README.md?raw';
import licenseRaw from '../../crummium_wpe/LICENSE?raw';
import installDepsRaw from '../../crummium_wpe/scripts/install_deps.sh?raw';
import mainCppRaw from '../../crummium_wpe/src/main.cpp?raw';
import browserWindowHppRaw from '../../crummium_wpe/src/browser_window.hpp?raw';
import browserWindowCppRaw from '../../crummium_wpe/src/browser_window.cpp?raw';
import glViewportHppRaw from '../../crummium_wpe/src/gl_viewport.hpp?raw';
import glViewportCppRaw from '../../crummium_wpe/src/gl_viewport.cpp?raw';
import wpeBridgeHppRaw from '../../crummium_wpe/src/wpe_bridge.hpp?raw';
import wpeBridgeCppRaw from '../../crummium_wpe/src/wpe_bridge.cpp?raw';
import keymapHppRaw from '../../crummium_wpe/src/keymap.hpp?raw';
import keymapCppRaw from '../../crummium_wpe/src/keymap.cpp?raw';
import memMonitorHppRaw from '../../crummium_wpe/src/mem_monitor.hpp?raw';
import memMonitorCppRaw from '../../crummium_wpe/src/mem_monitor.cpp?raw';

export type CodeLanguage = 'cpp' | 'cmake' | 'bash' | 'markdown';

export interface ProjectFile {
  path: string;
  name: string;
  group: 'Build & Docs' | 'Core WPE Bridge' | 'FLTK UI Shell' | 'Input Mapping';
  language: CodeLanguage;
  summary: string;
  executable?: boolean;
  content: string;
  lines: number;
}

function makeFile(
  path: string,
  group: ProjectFile['group'],
  language: CodeLanguage,
  summary: string,
  content: string,
  executable = false
): ProjectFile {
  const normalized = content.replace(/\r\n/g, '\n');
  const name = path.split('/').pop() || path;
  const lines = normalized.split('\n').length;
  return {
    path,
    name,
    group,
    language,
    summary,
    executable,
    content: normalized,
    lines,
  };
}

export const PROJECT_FILES: ProjectFile[] = [
  makeFile(
    'CMakeLists.txt',
    'Build & Docs',
    'cmake',
    'Auto-detects wpe-webkit-2.0 / 1.1 / 1.0, WPEBackend-fdo, EGL, GL, GLib, xkbcommon, and FLTK 1.3 / 1.4.',
    cmakeRaw
  ),
  makeFile(
    'src/main.cpp',
    'FLTK UI Shell',
    'cpp',
    'CLI flag parsing, early WebKit env configuration, POSIX signal handling, and GLib-in-FLTK timer loop.',
    mainCppRaw
  ),
  makeFile(
    'src/wpe_bridge.hpp',
    'Core WPE Bridge',
    'cpp',
    'Toolkit-agnostic WpeBridge interface supporting zero-copy EGLImage and SHM buffer export paths.',
    wpeBridgeHppRaw
  ),
  makeFile(
    'src/wpe_bridge.cpp',
    'Core WPE Bridge',
    'cpp',
    'WPEBackend-fdo callbacks, aggressive low-RAM WebKit settings, input dispatch, and clean WebProcess teardown.',
    wpeBridgeCppRaw
  ),
  makeFile(
    'src/gl_viewport.hpp',
    'FLTK UI Shell',
    'cpp',
    'Fl_Gl_Window subclass header for OpenGL frame compositing and event capture.',
    glViewportHppRaw
  ),
  makeFile(
    'src/gl_viewport.cpp',
    'FLTK UI Shell',
    'cpp',
    'Dynamic glEGLImageTargetTexture2DOES binding, SHM glTexSubImage2D fallback, quad rendering, and input forwarding.',
    glViewportCppRaw
  ),
  makeFile(
    'src/browser_window.hpp',
    'FLTK UI Shell',
    'cpp',
    'Minimalist flat FLTK Fl_Double_Window shell declaration.',
    browserWindowHppRaw
  ),
  makeFile(
    'src/browser_window.cpp',
    'FLTK UI Shell',
    'cpp',
    'Compact 36px dark toolbar (Back, Forward, Reload/Stop, URL input), 2px load hairline, and close teardown.',
    browserWindowCppRaw
  ),
  makeFile(
    'src/keymap.hpp',
    'Input Mapping',
    'cpp',
    'FLTK-to-WPE XKB keysym, evdev+8 hardware keycode, and modifier translator header.',
    keymapHppRaw
  ),
  makeFile(
    'src/keymap.cpp',
    'Input Mapping',
    'cpp',
    'Complete libxkbcommon reverse-lookup keymap and UTF-8/shortcut translation for X11, XLibre, and Wayland.',
    keymapCppRaw
  ),
  makeFile(
    'src/mem_monitor.hpp',
    'Core WPE Bridge',
    'cpp',
    'Linux /proc process-tree RSS memory sampler header for CrummyHunt and WPE subprocesses.',
    memMonitorHppRaw
  ),
  makeFile(
    'src/mem_monitor.cpp',
    'Core WPE Bridge',
    'cpp',
    'Reads live RSS from /proc/<pid>/stat and /proc/<pid>/statm across UI + WPEWebProcess + WPENetworkProcess.',
    memMonitorCppRaw
  ),
  makeFile(
    'scripts/install_deps.sh',
    'Build & Docs',
    'bash',
    'Ubuntu / Debian / Armbian dependency installer and Release CMake builder.',
    installDepsRaw,
    true
  ),
  makeFile(
    'README.md',
    'Build & Docs',
    'markdown',
    'Project goal, Trixie/Ubuntu/Debian/Armbian prerequisites, build commands, CLI flags, and license.',
    readmeRaw
  ),
  makeFile(
    'LICENSE',
    'Build & Docs',
    'markdown',
    'GNU General Public License v3.0-or-later notice crediting Andrew D. Harris with the help of Gemini.',
    licenseRaw
  ),
];

export interface LowRamSetting {
  key: string;
  value: string;
  scope: string;
  impact: string;
  file: string;
  searchToken: string;
}

export const LOW_RAM_SETTINGS: LowRamSetting[] = [
  {
    key: 'Cache Model',
    value: 'WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER',
    scope: 'WebKitWebContext',
    impact: 'Disables in-memory back/forward page caches and minimizes resource cache pools.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER',
  },
  {
    key: 'Context Storage',
    value: 'Ephemeral (default)',
    scope: 'WebKitWebContext / NetworkSession',
    impact: 'Eliminates persistent IndexedDB, disk cache growth, and cookie SQLite overhead.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'new_ephemeral',
  },
  {
    key: 'Process Model',
    value: 'SHARED_SECONDARY_PROCESS + Single View',
    scope: 'WebKitWebContext + decide-policy',
    impact: 'Prevents multiple WebKitWebProcess instances across navigations and target="_blank" links.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'WEBKIT_PROCESS_MODEL_SHARED_SECONDARY_PROCESS',
  },
  {
    key: 'RSS Warning Guard',
    value: '188 MB initial, then every +25 MB',
    scope: 'BrowserWindow + mem_monitor.cpp',
    impact: 'Polls Linux /proc process-tree RSS while Media is OFF; lets user enlarge cap live or opt into Media mode.',
    file: 'src/browser_window.cpp',
    searchToken: 'poll_memory_usage',
  },
  {
    key: 'On-Demand Media Toggle',
    value: 'OFF at startup (Media: OFF / ON button)',
    scope: 'WpeBridge::set_media_mode_enabled',
    impact: 'Loads MSE, WebAudio, WebGL, and HW on-demand only when clicked, silencing RAM warnings without restart.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'set_media_mode_enabled',
  },
  {
    key: 'Memory Pressure Limit',
    value: '384 MB hard cap (CLI --mem-limit-mb)',
    scope: 'WebKitMemoryPressureSettings',
    impact: 'Triggers conservative GC at 50%, strict purge at 75%, and recycle at 95%; expands dynamically with Cap setting.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'webkit_memory_pressure_settings_set_memory_limit',
  },
  {
    key: 'enable-webgl',
    value: 'FALSE',
    scope: 'WebKitSettings',
    impact: 'Prevents WebGL context creation and GPU shader/buffer heap allocations.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'webkit_settings_set_enable_webgl',
  },
  {
    key: 'enable-webaudio',
    value: 'FALSE',
    scope: 'WebKitSettings',
    impact: 'Avoids audio graph threads and GStreamer/PulseAudio worker initialization.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'webkit_settings_set_enable_webaudio',
  },
  {
    key: 'enable-media-stream / mediasource',
    value: 'FALSE',
    scope: 'WebKitSettings',
    impact: 'Blocks WebRTC capture pipelines and MSE video decode buffer rings.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'webkit_settings_set_enable_media_stream',
  },
  {
    key: 'enable-smooth-scrolling',
    value: 'FALSE',
    scope: 'WebKitSettings',
    impact: 'Removes kinetic animation timers for deterministic low-CPU scrolling.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'webkit_settings_set_enable_smooth_scrolling',
  },
  {
    key: 'enable-page-cache',
    value: 'FALSE',
    scope: 'WebKitSettings',
    impact: 'Drops suspended DOM trees immediately on navigation to reclaim heap.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'enable-page-cache',
  },
  {
    key: 'enable-developer-extras',
    value: 'FALSE',
    scope: 'WebKitSettings',
    impact: 'Skips Web Inspector backend agent hooks and DOM instrumentation.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'webkit_settings_set_enable_developer_extras',
  },
  {
    key: 'hardware-acceleration-policy',
    value: 'WEBKIT_HARDWARE_ACCELERATION_POLICY_NEVER',
    scope: 'WebKitSettings',
    impact: 'Prevents multi-layer GPU texture backing stores on memory-constrained SBCs.',
    file: 'src/wpe_bridge.cpp',
    searchToken: 'hardware-acceleration-policy',
  },
  {
    key: 'WEBKIT_DISABLE_COMPOSITING_MODE',
    value: '1 (via --no-compositing)',
    scope: 'Process Environment (main.cpp)',
    impact: 'Set prior to WebKit initialization to force flat non-composited rendering.',
    file: 'src/main.cpp',
    searchToken: 'WEBKIT_DISABLE_COMPOSITING_MODE',
  },
];

export interface DistroProfile {
  id: 'ubuntu24' | 'ubuntu22' | 'armbian';
  label: string;
  arch: string;
  wpeApi: string;
  fltkPkg: string;
  aptCommand: string;
  notes: string;
}

export const DISTRO_PROFILES: DistroProfile[] = [
  {
    id: 'ubuntu24',
    label: 'Ubuntu 24.04 / Debian 13',
    arch: 'x86_64 & ARM64',
    wpeApi: 'wpe-webkit-2.0',
    fltkPkg: 'libfltk1.3-dev (or libfltk1.4-dev)',
    aptCommand: `sudo apt update && sudo apt install -y \\
  build-essential cmake pkg-config \\
  libfltk1.3-dev libwpewebkit-2.0-dev \\
  libwpe-1.0-dev libwpebackend-fdo-1.0-dev \\
  libegl-dev libgles2-mesa-dev libgl-dev \\
  libglib2.0-dev libxkbcommon-dev libwayland-dev`,
    notes: 'CMake automatically defines CRUMMY_WPE_API_2=1 and pairs WebKitNetworkSession ephemeral mode with WebKitMemoryPressureSettings.',
  },
  {
    id: 'ubuntu22',
    label: 'Ubuntu 22.04 / Debian 12',
    arch: 'x86_64 & ARM64',
    wpeApi: 'wpe-webkit-1.1',
    fltkPkg: 'libfltk1.3-dev',
    aptCommand: `sudo apt update && sudo apt install -y \\
  build-essential cmake pkg-config \\
  libfltk1.3-dev libwpewebkit-1.1-dev \\
  libwpe-1.0-dev libwpebackend-fdo-1.0-dev \\
  libegl-dev libgles2-mesa-dev libgl-dev \\
  libglib2.0-dev libxkbcommon-dev libwayland-dev`,
    notes: 'CMake automatically defines CRUMMY_WPE_API_1=1 and enables WEBKIT_PROCESS_MODEL_SHARED_SECONDARY_PROCESS alongside webkit_web_context_new_ephemeral().',
  },
  {
    id: 'armbian',
    label: 'Armbian Bookworm / Noble',
    arch: 'ARM64 (RK3588 / Allwinner / RPi)',
    wpeApi: 'wpe-webkit-1.1 or 2.0',
    fltkPkg: 'libfltk1.3-dev',
    aptCommand: `sudo apt update && sudo apt install -y \\
  build-essential cmake pkg-config \\
  libfltk1.3-dev libwpewebkit-1.1-dev \\
  libwpe-1.0-dev libwpebackend-fdo-1.0-dev \\
  libegl-dev libgles2-mesa-dev libgl-dev \\
  libglib2.0-dev libxkbcommon-dev libwayland-dev`,
    notes: 'On Panfrost / Lima / VideoCore SBCs running X11/XLibre, pass --shm-only --no-compositing --mem-limit-mb 128 for minimal VRAM and RAM usage.',
  },
];
