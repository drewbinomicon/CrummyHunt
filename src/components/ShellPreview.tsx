import React, { useEffect, useRef, useState } from 'react';

interface DemoPage {
  url: string;
  title: string;
  heading: string;
  body: string[];
  links: Array<{ label: string; url: string }>;
}

const DEMO_PAGES: Record<string, DemoPage> = {
  'https://lite.duckduckgo.com/lite/': {
    url: 'https://lite.duckduckgo.com/lite/',
    title: 'DuckDuckGo Lite',
    heading: 'DuckDuckGo Lite (Text-Only Search)',
    body: [
      'Minimal HTML surface ideal for CrummyHunt on low-RAM SBCs and lightweight Linux desktops.',
      'Click links, move the pointer, scroll the wheel, or press keys inside this FLTK viewport to inspect the exact WPE events dispatched by CrummyGlViewport::handle().',
    ],
    links: [
      { label: 'WPE WebKit Project Docs', url: 'https://wpewebkit.org/' },
      { label: 'FLTK 1.4 Toolkit Overview', url: 'https://www.fltk.org/' },
      { label: 'Example Minimal Document', url: 'https://example.org/' },
    ],
  },
  'https://wpewebkit.org/': {
    url: 'https://wpewebkit.org/',
    title: 'WPE WebKit',
    heading: 'WPE WebKit — Embedded Web Engine',
    body: [
      'WPE is the official WebKit port for embedded and lightweight Linux systems, decoupling rendering from GTK/GDK via libwpe and WPEBackend-fdo.',
      'In CrummyHunt, frames arrive via export_fdo_egl_image (Wayland / EGL) or export_shm_buffer (X11 / GLX fallback) and render onto an FLTK OpenGL quad.',
    ],
    links: [
      { label: 'Back to DuckDuckGo Lite', url: 'https://lite.duckduckgo.com/lite/' },
      { label: 'FLTK 1.4 Toolkit Overview', url: 'https://www.fltk.org/' },
    ],
  },
  'https://www.fltk.org/': {
    url: 'https://www.fltk.org/',
    title: 'FLTK — Fast Light Toolkit',
    heading: 'FLTK 1.3 / 1.4 Desktop Shell',
    body: [
      'FLTK compiles to a tiny static/shared footprint with zero GTK/GDK overhead and supports both X11/XLibre and Wayland backends natively.',
      'CrummyHunt builds its 36px dark toolbar with FL_FLAT_BOX widgets and embeds WPE inside CrummyGlViewport : Fl_Gl_Window.',
    ],
    links: [
      { label: 'WPE WebKit Project Docs', url: 'https://wpewebkit.org/' },
      { label: 'Example Minimal Document', url: 'https://example.org/' },
    ],
  },
  'https://example.org/': {
    url: 'https://example.org/',
    title: 'Example Domain',
    heading: 'Example Domain',
    body: [
      'This domain is for use in illustrative examples in documents. Zero WebGL, zero WebAudio, zero MediaSource, zero page cache.',
      'Opening external links reuses the single WebKitWebView via decide-policy interception so only one WebKitWebProcess runs.',
    ],
    links: [
      { label: 'Return to DuckDuckGo Lite', url: 'https://lite.duckduckgo.com/lite/' },
    ],
  },
};

interface DispatchedEvent {
  id: number;
  fltkEvent: string;
  wpeCall: string;
  payload: string;
}

export const ShellPreview: React.FC = () => {
  const [history, setHistory] = useState<string[]>(['https://lite.duckduckgo.com/lite/']);
  const [historyIdx, setHistoryIdx] = useState(0);
  const [urlBar, setUrlBar] = useState('https://lite.duckduckgo.com/lite/');
  const [loadingProgress, setLoadingProgress] = useState<number | null>(null);
  const [transport, setTransport] = useState<'EGLImage' | 'SHM'>('EGLImage');
  const [events, setEvents] = useState<DispatchedEvent[]>([
    {
      id: 1,
      fltkEvent: 'INIT',
      wpeCall: 'wpe_view_backend_dispatch_set_size',
      payload: 'w=1024, h=682, scale=1.0',
    },
  ]);

  const eventIdRef = useRef(2);
  const urlInputRef = useRef<HTMLInputElement | null>(null);
  const lastMoveRef = useRef(0);

  const currentUrl = history[historyIdx];
  const currentPage: DemoPage = DEMO_PAGES[currentUrl] ?? {
    url: currentUrl,
    title: currentUrl,
    heading: currentUrl,
    body: [
      'Simulated CrummyHunt viewport preview for custom URL navigation.',
      'In the compiled C++17 Linux binary, WpeBridge::navigate() normalizes this URI and invokes webkit_web_view_load_uri().',
    ],
    links: [
      { label: 'Return to DuckDuckGo Lite', url: 'https://lite.duckduckgo.com/lite/' },
    ],
  };

  const pushEvent = (fltkEvent: string, wpeCall: string, payload: string) => {
    const id = eventIdRef.current++;
    setEvents((prev) => [{ id, fltkEvent, wpeCall, payload }, ...prev].slice(0, 14));
  };

  const navigateTo = (raw: string) => {
    const trimmed = raw.trim();
    if (!trimmed) return;
    const normalized = trimmed.includes('://') ? trimmed : `https://${trimmed}`;

    setLoadingProgress(0.25);
    window.setTimeout(() => setLoadingProgress(0.75), 90);
    window.setTimeout(() => setLoadingProgress(null), 220);

    const nextHistory = history.slice(0, historyIdx + 1);
    nextHistory.push(normalized);
    setHistory(nextHistory);
    setHistoryIdx(nextHistory.length - 1);
    setUrlBar(normalized);
    pushEvent('FL_WHEN_ENTER', 'webkit_web_view_load_uri', normalized);
  };

  const goBack = () => {
    if (historyIdx <= 0) return;
    const idx = historyIdx - 1;
    setHistoryIdx(idx);
    setUrlBar(history[idx]);
    pushEvent('BTN_BACK', 'webkit_web_view_go_back', history[idx]);
  };

  const goForward = () => {
    if (historyIdx >= history.length - 1) return;
    const idx = historyIdx + 1;
    setHistoryIdx(idx);
    setUrlBar(history[idx]);
    pushEvent('BTN_FWD', 'webkit_web_view_go_forward', history[idx]);
  };

  const reload = () => {
    setLoadingProgress(0.3);
    window.setTimeout(() => setLoadingProgress(0.85), 90);
    window.setTimeout(() => setLoadingProgress(null), 220);
    pushEvent('BTN_RELOAD', 'webkit_web_view_reload', currentUrl);
  };

  useEffect(() => {
    const onGlobalKey = (e: KeyboardEvent) => {
      if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'l') {
        e.preventDefault();
        urlInputRef.current?.focus();
        urlInputRef.current?.select();
        pushEvent('FL_KEYDOWN (Ctrl+L)', 'BrowserWindow::focus_url_bar', 'select all');
      }
    };
    window.addEventListener('keydown', onGlobalKey);
    return () => window.removeEventListener('keydown', onGlobalKey);
  }, []);

  const getRelativeCoords = (e: React.MouseEvent<HTMLDivElement>) => {
    const rect = e.currentTarget.getBoundingClientRect();
    return {
      x: Math.max(0, Math.round(e.clientX - rect.left)),
      y: Math.max(0, Math.round(e.clientY - rect.top)),
    };
  };

  return (
    <div className="flex-1 overflow-y-auto bg-[#0d1117]">
      <div className="max-w-[1220px] mx-auto px-6 py-8 space-y-6">
        <div className="flex flex-col md:flex-row md:items-end justify-between gap-4">
          <div>
            <h1 className="text-xl font-semibold text-[#f0f6fc] tracking-tight">
              CrummyHunt FLTK Shell & Input Bridge Preview
            </h1>
            <p className="text-sm text-[#8b949e] mt-1">
              Interactive simulation of the flat dark FLTK window layout (<code className="font-mono text-xs text-[#c9d1d9]">BrowserWindow</code> + <code className="font-mono text-xs text-[#c9d1d9]">CrummyGlViewport</code>). Click, scroll, or type inside the viewport to trace WPE input dispatch.
            </p>
          </div>

          <div className="inline-flex items-center p-1 bg-[#161b22] border border-[#262c36] rounded-lg shrink-0">
            <button
              type="button"
              onClick={() => {
                setTransport('EGLImage');
                pushEvent('MODE', 'wpe_fdo_initialize_for_egl_display', 'Wayland / EGL zero-copy');
              }}
              className={`px-3 py-1.5 text-xs font-medium rounded-md transition-colors whitespace-nowrap shrink-0 ${
                transport === 'EGLImage'
                  ? 'bg-[#262c36] text-[#f0f6fc]'
                  : 'text-[#8b949e] hover:text-[#e6edf3]'
              }`}
            >
              Wayland / EGLImage
            </button>
            <button
              type="button"
              onClick={() => {
                setTransport('SHM');
                pushEvent('MODE', 'wpe_fdo_initialize_shm', 'X11/GLX SHM fallback');
              }}
              className={`px-3 py-1.5 text-xs font-medium rounded-md transition-colors whitespace-nowrap shrink-0 ${
                transport === 'SHM'
                  ? 'bg-[#262c36] text-[#f0f6fc]'
                  : 'text-[#8b949e] hover:text-[#e6edf3]'
              }`}
            >
              X11 / SHM Fallback
            </button>
          </div>
        </div>

        <div className="grid grid-cols-1 lg:grid-cols-12 gap-6 items-start">
          {/* Simulated FLTK Window */}
          <div className="lg:col-span-8 border border-[#30363d] rounded-md overflow-hidden bg-[#16181c]">
            {/* Minimalist Linux WM Titlebar */}
            <div className="px-3 py-1.5 bg-[#121418] border-b border-[#262c36] flex items-center justify-between text-xs text-[#8b949e] select-none">
              <span className="truncate font-medium text-[#c9d1d9]">
                {currentPage.title} - CrummyHunt
              </span>
              <span className="font-mono text-[11px] text-[#6e7681] shrink-0">
                FLTK · {transport}
              </span>
            </div>

            {/* Authentic 36px Flat FLTK Toolbar: [<] [>] [R] [URL Bar] */}
            <form
              onSubmit={(e) => {
                e.preventDefault();
                navigateTo(urlBar);
              }}
              className="h-[36px] px-[5px] bg-[#1e2127] flex items-center gap-[4px]"
            >
              <button
                type="button"
                onClick={goBack}
                disabled={historyIdx <= 0}
                title="Back (Alt+Left)"
                className="w-[28px] h-[26px] bg-[#282c34] active:bg-[#353b46] disabled:text-[#626875] disabled:cursor-not-allowed text-[#e6e8ec] text-xs font-bold flex items-center justify-center shrink-0 cursor-pointer"
              >
                &lt;
              </button>
              <button
                type="button"
                onClick={goForward}
                disabled={historyIdx >= history.length - 1}
                title="Forward (Alt+Right)"
                className="w-[28px] h-[26px] bg-[#282c34] active:bg-[#353b46] disabled:text-[#626875] disabled:cursor-not-allowed text-[#e6e8ec] text-xs font-bold flex items-center justify-center shrink-0 cursor-pointer"
              >
                &gt;
              </button>
              <button
                type="button"
                onClick={reload}
                title="Reload / Stop (Ctrl+R)"
                className="w-[28px] h-[26px] bg-[#282c34] active:bg-[#353b46] text-[#e6e8ec] text-xs font-bold flex items-center justify-center shrink-0 mr-[2px] cursor-pointer"
              >
                {loadingProgress !== null ? 'X' : 'R'}
              </button>
              <input
                ref={urlInputRef}
                type="text"
                value={urlBar}
                onChange={(e) => setUrlBar(e.target.value)}
                aria-label="CrummyHunt URL input"
                className="flex-1 h-[26px] px-2 bg-[#121418] text-[#e6e8ec] font-mono text-[12.5px] focus:outline-none focus:ring-1 focus:ring-[#3b82f6]"
              />
            </form>

            {/* 2px Load Progress Hairline */}
            <div className="h-[2px] w-full bg-[#2a2f3a] relative overflow-hidden">
              {loadingProgress !== null && (
                <div
                  className="h-full bg-[#3b82f6] transition-all duration-100"
                  style={{ width: `${Math.round(loadingProgress * 100)}%` }}
                />
              )}
            </div>

            {/* Simulated CrummyGlViewport */}
            <div
              tabIndex={0}
              onMouseDown={(e) => {
                const { x, y } = getRelativeCoords(e);
                pushEvent(
                  'FL_PUSH',
                  'wpe_view_backend_dispatch_pointer_event',
                  `btn=${e.button + 1}, state=1, x=${x}, y=${y}`
                );
              }}
              onMouseUp={(e) => {
                const { x, y } = getRelativeCoords(e);
                pushEvent(
                  'FL_RELEASE',
                  'wpe_view_backend_dispatch_pointer_event',
                  `btn=${e.button + 1}, state=0, x=${x}, y=${y}`
                );
              }}
              onMouseMove={(e) => {
                const now = performance.now();
                if (now - lastMoveRef.current < 160) return;
                lastMoveRef.current = now;
                const { x, y } = getRelativeCoords(e);
                pushEvent(
                  'FL_MOVE',
                  'wpe_view_backend_dispatch_pointer_event',
                  `motion, x=${x}, y=${y}`
                );
              }}
              onWheel={(e) => {
                const { x, y } = getRelativeCoords(e);
                const val = e.deltaY > 0 ? -30 : 30;
                pushEvent(
                  'FL_MOUSEWHEEL',
                  'wpe_view_backend_dispatch_axis_event',
                  `axis=0, value=${val}, x=${x}, y=${y}`
                );
              }}
              onKeyDown={(e) => {
                if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'l') return;
                pushEvent(
                  'FL_KEYDOWN',
                  'wpe_view_backend_dispatch_keyboard_event',
                  `key="${e.key}", pressed=1, mods=${e.ctrlKey ? 'CTRL' : e.shiftKey ? 'SHIFT' : '0'}`
                );
              }}
              className="min-h-[380px] p-6 bg-[#f7f8fa] text-[#111827] focus:outline-none cursor-default"
            >
              <div className="max-w-xl space-y-4">
                <div className="text-[11px] font-mono text-[#6b7280]">
                  {currentPage.url}
                </div>
                <h2 className="text-lg font-semibold text-[#111827]">
                  {currentPage.heading}
                </h2>
                {currentPage.body.map((p, idx) => (
                  <p key={idx} className="text-sm text-[#374151] leading-relaxed">
                    {p}
                  </p>
                ))}
                <div className="pt-2 space-y-1.5">
                  <div className="text-xs font-medium text-[#6b7280]">
                    Links (click to test single-view navigation):
                  </div>
                  <ul className="space-y-1">
                    {currentPage.links.map((link) => (
                      <li key={link.url}>
                        <button
                          type="button"
                          onClick={(e) => {
                            e.stopPropagation();
                            navigateTo(link.url);
                          }}
                          className="text-sm text-[#1d4ed8] underline hover:text-[#1e40af] text-left cursor-pointer"
                        >
                          {link.label}
                        </button>
                      </li>
                    ))}
                  </ul>
                </div>
              </div>
            </div>
          </div>

          {/* Right Panel: Live Dispatched WPE Events Trace */}
          <div className="lg:col-span-4 border border-[#262c36] rounded-lg bg-[#11161d] overflow-hidden">
            <div className="px-4 py-3 border-b border-[#262c36] flex items-center justify-between">
              <div>
                <div className="text-xs font-semibold text-[#f0f6fc]">
                  FLTK -&gt; WPE Dispatch Trace
                </div>
                <div className="text-[11px] text-[#8b949e] mt-0.5">
                  Real function signatures from wpe_bridge.cpp
                </div>
              </div>
              <button
                type="button"
                onClick={() => setEvents([])}
                className="text-xs text-[#8b949e] hover:text-[#e6edf3] transition-colors"
              >
                Clear
              </button>
            </div>

            <div className="divide-y divide-[#1f242c] max-h-[418px] overflow-y-auto font-mono text-[11px]">
              {events.length === 0 ? (
                <div className="p-6 text-center text-[#7d8590] font-sans text-xs">
                  Interact with the CrummyHunt viewport on the left to observe translated WPE backend calls.
                </div>
              ) : (
                events.map((ev) => (
                  <div key={ev.id} className="px-3.5 py-2 space-y-0.5">
                    <div className="flex items-center justify-between gap-2">
                      <span className="text-[#ffa657]">{ev.fltkEvent}</span>
                      <span className="text-[#6e7681] tabular-nums">#{ev.id}</span>
                    </div>
                    <div className="text-[#d2a8ff] truncate">{ev.wpeCall}</div>
                    <div className="text-[#8b949e] truncate">{ev.payload}</div>
                  </div>
                ))
              )}
            </div>
          </div>
        </div>
      </div>
    </div>
  );
};
