import React, { useEffect, useRef, useState } from 'react';

interface DemoPage {
  url: string;
  title: string;
  heading: string;
  baseRssMb: number;
  heavyFeed?: boolean;
  requiresMedia?: boolean;
  body: string[];
  links: Array<{ label: string; url: string }>;
}

const DEMO_PAGES: Record<string, DemoPage> = {
  'https://lite.duckduckgo.com/lite/': {
    url: 'https://lite.duckduckgo.com/lite/',
    title: 'DuckDuckGo Lite',
    heading: 'DuckDuckGo Lite (Text-Only Search)',
    baseRssMb: 86,
    body: [
      'Minimal HTML surface ideal for CrummyHunt on low-RAM SBCs and lightweight Linux desktops.',
      'Open the Facebook feed link below to test the live 188 MB / +25 MB RAM warning bar, or try YouTube to toggle the on-demand Media button.',
    ],
    links: [
      { label: 'Facebook Infinite Feed (test 188 MB + 25 MB RAM warnings)', url: 'https://www.facebook.com/' },
      { label: 'YouTube Player (test on-demand Media: ON toggle)', url: 'https://www.youtube.com/watch?v=demo' },
      { label: 'WPE WebKit Project Docs', url: 'https://wpewebkit.org/' },
    ],
  },
  'https://www.facebook.com/': {
    url: 'https://www.facebook.com/',
    title: 'Facebook Feed',
    heading: 'Facebook — Heavy JavaScript Feed Simulation',
    baseRssMb: 162,
    heavyFeed: true,
    body: [
      'Scroll inside this viewport (or click "Scroll Feed (+14 MB)") with Media: OFF to simulate heavy DOM/JS heap growth.',
      'At 188 MB, the inline FLTK warning bar triggers—and re-warns every +25 MB (213 MB, 238 MB, 263 MB...) unless you enlarge the Cap or press Media: ON.',
    ],
    links: [
      { label: 'Switch to YouTube (Media test)', url: 'https://www.youtube.com/watch?v=demo' },
      { label: 'Back to DuckDuckGo Lite (low RAM)', url: 'https://lite.duckduckgo.com/lite/' },
    ],
  },
  'https://www.youtube.com/watch?v=demo': {
    url: 'https://www.youtube.com/watch?v=demo',
    title: 'YouTube Video',
    heading: 'YouTube — Adaptive MSE / WebAudio Test',
    baseRssMb: 148,
    requiresMedia: true,
    body: [
      'At startup, CrummyHunt keeps MediaSource (MSE), WebAudio, WebGL, and GPU hardware acceleration OFF to avoid RAM bloat.',
      'Click "Media: OFF" in the toolbar to enable those flags on demand without restarting the browser.',
    ],
    links: [
      { label: 'Open Facebook Feed (RAM warning test)', url: 'https://www.facebook.com/' },
      { label: 'Back to DuckDuckGo Lite', url: 'https://lite.duckduckgo.com/lite/' },
    ],
  },
  'https://wpewebkit.org/': {
    url: 'https://wpewebkit.org/',
    title: 'WPE WebKit',
    heading: 'WPE WebKit — Embedded Web Engine',
    baseRssMb: 98,
    body: [
      'WPE is the official WebKit port for embedded and lightweight Linux systems, decoupling rendering from GTK/GDK via libwpe and WPEBackend-fdo.',
      'Frames arrive via export_fdo_egl_image (Wayland / EGL) or export_shm_buffer (X11 / GLX fallback) and render onto an FLTK OpenGL quad.',
    ],
    links: [
      { label: 'Facebook Infinite Feed (RAM warning test)', url: 'https://www.facebook.com/' },
      { label: 'Back to DuckDuckGo Lite', url: 'https://lite.duckduckgo.com/lite/' },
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
  const [history, setHistory] = useState<string[]>(['https://www.facebook.com/']);
  const [historyIdx, setHistoryIdx] = useState(0);
  const [urlBar, setUrlBar] = useState('https://www.facebook.com/');
  const [loadingProgress, setLoadingProgress] = useState<number | null>(null);
  const [transport, setTransport] = useState<'EGLImage' | 'SHM'>('EGLImage');

  // Mirrors BrowserWindow's exact RAM guard & Media toggle state
  const [mediaMode, setMediaMode] = useState(false);
  const [warnCapMb, setWarnCapMb] = useState(188);
  const [capInputText, setCapInputText] = useState('188');
  const [nextWarnMb, setNextWarnMb] = useState(188);
  const [simRssMb, setSimRssMb] = useState(162);
  const [warnBanner, setWarnBanner] = useState<{ rss: number; next: number } | null>(null);

  const [events, setEvents] = useState<DispatchedEvent[]>([
    {
      id: 1,
      fltkEvent: 'INIT',
      wpeCall: 'WpeBridge::configure_low_ram_settings',
      payload: 'media=OFF, warn_cap=188MB, step=+25MB',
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
    baseRssMb: 104,
    body: [
      'Simulated CrummyHunt viewport preview for custom URL navigation.',
      'In the compiled C++17 Linux binary, WpeBridge::navigate() normalizes this URI and invokes webkit_web_view_load_uri().',
    ],
    links: [
      { label: 'Open Facebook Feed (RAM warning test)', url: 'https://www.facebook.com/' },
      { label: 'Return to DuckDuckGo Lite', url: 'https://lite.duckduckgo.com/lite/' },
    ],
  };

  const pushEvent = (fltkEvent: string, wpeCall: string, payload: string) => {
    const id = eventIdRef.current++;
    setEvents((prev) => [{ id, fltkEvent, wpeCall, payload }, ...prev].slice(0, 14));
  };

  const evaluateRssAgainstCap = (
    rss: number,
    cap: number,
    currentNext: number,
    isMediaOn: boolean
  ) => {
    if (isMediaOn) {
      setWarnBanner(null);
      return;
    }
    if (rss + 15 < cap) {
      setNextWarnMb(cap);
      setWarnBanner(null);
      return;
    }
    if (rss >= currentNext) {
      const stepsPast = rss >= cap ? Math.floor((rss - cap) / 25) : 0;
      const computedNext = cap + (stepsPast + 1) * 25;
      setNextWarnMb(computedNext);
      setWarnBanner({ rss, next: computedNext });
      pushEvent(
        'RSS_WARN',
        'BrowserWindow::show_memory_warning',
        `rss=${rss}MB >= ${currentNext}MB (next=${computedNext}MB)`
      );
    }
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

    const targetPage = DEMO_PAGES[normalized];
    const nextRss = targetPage ? targetPage.baseRssMb : 104;
    setSimRssMb(nextRss);
    evaluateRssAgainstCap(nextRss, warnCapMb, warnCapMb, mediaMode);
    pushEvent('FL_WHEN_ENTER', 'webkit_web_view_load_uri', normalized);
  };

  const applyMediaMode = (enabled: boolean) => {
    setMediaMode(enabled);
    if (enabled) {
      setWarnBanner(null);
      pushEvent(
        'BTN_MEDIA',
        'WpeBridge::set_media_mode_enabled(true)',
        'MSE=1, WebAudio=1, WebGL=1, HW=ON_DEMAND, warnings=SILENCED'
      );
    } else {
      setNextWarnMb(warnCapMb);
      pushEvent(
        'BTN_MEDIA',
        'WpeBridge::set_media_mode_enabled(false)',
        `low-RAM defaults restored, warn_cap=${warnCapMb}MB`
      );
      evaluateRssAgainstCap(simRssMb, warnCapMb, warnCapMb, false);
    }
  };

  const applyWarningCap = (newCap: number) => {
    const clamped = Math.max(64, Math.min(4096, Math.round(newCap)));
    setWarnCapMb(clamped);
    setCapInputText(String(clamped));
    if (simRssMb < clamped) {
      setNextWarnMb(clamped);
      setWarnBanner(null);
    } else {
      const stepsPast = Math.floor((simRssMb - clamped) / 25);
      const nextStep = clamped + (stepsPast + 1) * 25;
      setNextWarnMb(nextStep);
      if (warnBanner) {
        setWarnBanner({ rss: simRssMb, next: nextStep });
      }
    }
    pushEvent(
      'CAP_UPDATE',
      'BrowserWindow::set_warning_cap_mb',
      `warn_cap=${clamped}MB, hard_pressure=${clamped + 128}MB`
    );
  };

  const simulateFeedScroll = (deltaMb = 14) => {
    const nextRss = simRssMb + deltaMb;
    setSimRssMb(nextRss);
    evaluateRssAgainstCap(nextRss, warnCapMb, nextWarnMb, mediaMode);
  };

  const goBack = () => {
    if (historyIdx <= 0) return;
    const idx = historyIdx - 1;
    setHistoryIdx(idx);
    setUrlBar(history[idx]);
    const p = DEMO_PAGES[history[idx]];
    const nextRss = p ? p.baseRssMb : 104;
    setSimRssMb(nextRss);
    evaluateRssAgainstCap(nextRss, warnCapMb, warnCapMb, mediaMode);
    pushEvent('BTN_BACK', 'webkit_web_view_go_back', history[idx]);
  };

  const goForward = () => {
    if (historyIdx >= history.length - 1) return;
    const idx = historyIdx + 1;
    setHistoryIdx(idx);
    setUrlBar(history[idx]);
    const p = DEMO_PAGES[history[idx]];
    const nextRss = p ? p.baseRssMb : 104;
    setSimRssMb(nextRss);
    evaluateRssAgainstCap(nextRss, warnCapMb, warnCapMb, mediaMode);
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
      <div className="max-w-[1240px] mx-auto px-6 py-8 space-y-6">
        <div className="flex flex-col md:flex-row md:items-end justify-between gap-4">
          <div>
            <h1 className="text-xl font-semibold text-[#f0f6fc] tracking-tight">
              CrummyHunt FLTK Shell & RAM Guard Preview
            </h1>
            <p className="text-sm text-[#8b949e] mt-1">
              Test the on-demand <code className="font-mono text-xs text-[#c9d1d9]">Media: OFF / ON</code> toggle, the live <code className="font-mono text-xs text-[#c9d1d9]">Cap</code> setting, and the 188 MB / +25 MB warning bar while scrolling Facebook.
            </p>
          </div>

          <div className="inline-flex items-center p-1 bg-[#161b22] border border-[#262c36] rounded-lg shrink-0">
            <button
              type="button"
              onClick={() => {
                setTransport('EGLImage');
                pushEvent('MODE', 'wpe_fdo_initialize_for_egl_display', 'Wayland / EGL zero-copy');
              }}
              className={`px-3 py-1.5 text-xs font-medium rounded-md transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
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
              className={`px-3 py-1.5 text-xs font-medium rounded-md transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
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
              <span className="font-mono text-[11px] text-[#8b949e] tabular-nums shrink-0">
                RSS {simRssMb} MB · {transport}
              </span>
            </div>

            {/* Authentic 36px Flat FLTK Toolbar: [<] [>] [R] [URL Bar] [Cap: 188] [Media: OFF] */}
            <div className="h-[36px] px-[5px] bg-[#1e2127] flex items-center gap-[4px]">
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

              <form
                onSubmit={(e) => {
                  e.preventDefault();
                  navigateTo(urlBar);
                }}
                className="flex-1 min-w-0"
              >
                <input
                  ref={urlInputRef}
                  type="text"
                  value={urlBar}
                  onChange={(e) => setUrlBar(e.target.value)}
                  aria-label="CrummyHunt URL input"
                  className="w-full h-[26px] px-2 bg-[#121418] text-[#e6e8ec] font-mono text-[12px] focus:outline-none focus:ring-1 focus:ring-[#3b82f6]"
                />
              </form>

              <form
                onSubmit={(e) => {
                  e.preventDefault();
                  const parsed = Number(capInputText);
                  if (!Number.isNaN(parsed) && parsed >= 64) {
                    applyWarningCap(parsed);
                  } else {
                    setCapInputText(String(warnCapMb));
                  }
                }}
                className="flex items-center gap-1 ml-1 shrink-0"
              >
                <span className="text-[11px] text-[#9aa2b1]">Cap:</span>
                <input
                  type="text"
                  inputMode="numeric"
                  value={capInputText}
                  onChange={(e) => setCapInputText(e.target.value)}
                  onBlur={() => {
                    const parsed = Number(capInputText);
                    if (!Number.isNaN(parsed) && parsed >= 64 && parsed !== warnCapMb) {
                      applyWarningCap(parsed);
                    } else {
                      setCapInputText(String(warnCapMb));
                    }
                  }}
                  title="RAM warning cap in MB (warns every +25 MB while Media is OFF)"
                  aria-label="RAM warning cap in MB"
                  className="w-[46px] h-[26px] px-1.5 bg-[#121418] text-[#e6e8ec] font-mono text-[12px] tabular-nums focus:outline-none focus:ring-1 focus:ring-[#3b82f6]"
                />
              </form>

              <button
                type="button"
                onClick={() => applyMediaMode(!mediaMode)}
                title="Enable MSE, WebAudio, WebGL & HW on-demand without loading at startup"
                className={`h-[26px] px-2.5 ml-1 text-[11.5px] font-bold text-[#e6e8ec] whitespace-nowrap shrink-0 cursor-pointer transition-colors ${
                  mediaMode
                    ? 'bg-[#3b82f6] hover:bg-[#2563eb]'
                    : 'bg-[#282c34] hover:bg-[#353b46]'
                }`}
              >
                {mediaMode ? 'Media: ON' : 'Media: OFF'}
              </button>
            </div>

            {/* 2px Load Progress Hairline */}
            <div className="h-[2px] w-full bg-[#2a2f3a] relative overflow-hidden">
              {loadingProgress !== null && (
                <div
                  className="h-full bg-[#3b82f6] transition-all duration-100"
                  style={{ width: `${Math.round(loadingProgress * 100)}%` }}
                />
              )}
            </div>

            {/* Collapsible 32px Inline FLTK RAM Warning Bar */}
            {warnBanner && !mediaMode && (
              <div className="min-h-[32px] px-2.5 py-1 bg-[#3a2810] border-b border-[#523916] flex flex-wrap items-center justify-between gap-2 text-xs">
                <span className="font-semibold text-[#fcd34d] font-mono tabular-nums">
                  RAM warning: {warnBanner.rss} MB RSS (cap {warnCapMb} MB; next at {warnBanner.next} MB)
                </span>
                <div className="flex items-center gap-1.5 shrink-0">
                  <button
                    type="button"
                    onClick={() => applyWarningCap(warnCapMb + 50)}
                    className="h-[24px] px-2 bg-[#523916] hover:bg-[#6b4b1e] text-[#e6e8ec] text-[11px] font-bold whitespace-nowrap cursor-pointer"
                  >
                    +50 MB Cap
                  </button>
                  <button
                    type="button"
                    onClick={() => applyMediaMode(true)}
                    className="h-[24px] px-2 bg-[#3b82f6] hover:bg-[#2563eb] text-white text-[11px] font-bold whitespace-nowrap cursor-pointer"
                  >
                    Enable Media
                  </button>
                  <button
                    type="button"
                    onClick={() => setWarnBanner(null)}
                    title="Dismiss until next +25 MB step"
                    className="h-[24px] w-[24px] bg-[#523916] hover:bg-[#6b4b1e] text-[#e6e8ec] text-[11px] font-bold cursor-pointer"
                  >
                    X
                  </button>
                </div>
              </div>
            )}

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
                if (now - lastMoveRef.current < 180) return;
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
                if (currentPage.heavyFeed && e.deltaY > 0) {
                  simulateFeedScroll(14);
                }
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

                {currentPage.heavyFeed && (
                  <div className="p-3.5 rounded border border-[#d1d5db] bg-white space-y-2.5">
                    <div className="flex items-center justify-between text-xs text-[#374151] font-mono tabular-nums">
                      <span>Simulated process-tree RSS: {simRssMb} MB</span>
                      <span>
                        {mediaMode
                          ? 'Warnings silenced (Media: ON)'
                          : `Next warning: ${nextWarnMb} MB`}
                      </span>
                    </div>
                    <div className="flex flex-wrap items-center gap-2">
                      <button
                        type="button"
                        onClick={(e) => {
                          e.stopPropagation();
                          simulateFeedScroll(14);
                        }}
                        className="px-3 py-1.5 rounded bg-[#1f2937] hover:bg-[#111827] text-white text-xs font-medium cursor-pointer"
                      >
                        Scroll Feed (+14 MB RSS)
                      </button>
                      <button
                        type="button"
                        onClick={(e) => {
                          e.stopPropagation();
                          setSimRssMb(162);
                          setNextWarnMb(warnCapMb);
                          setWarnBanner(null);
                        }}
                        className="px-3 py-1.5 rounded border border-[#d1d5db] bg-[#f9fafb] hover:bg-[#f3f4f6] text-[#374151] text-xs font-medium cursor-pointer"
                      >
                        Reset RSS to 162 MB
                      </button>
                    </div>
                  </div>
                )}

                {currentPage.requiresMedia && (
                  <div className="p-3.5 rounded border border-[#d1d5db] bg-white space-y-2">
                    <div className="text-xs font-medium text-[#111827]">
                      {mediaMode
                        ? 'MediaSource (MSE) + WebAudio + WebGL active — adaptive HD playback ready.'
                        : 'Adaptive MSE playback is disabled in low-RAM startup mode.'}
                    </div>
                    {!mediaMode && (
                      <button
                        type="button"
                        onClick={(e) => {
                          e.stopPropagation();
                          applyMediaMode(true);
                        }}
                        className="px-3 py-1.5 rounded bg-[#2563eb] hover:bg-[#1d4ed8] text-white text-xs font-medium cursor-pointer"
                      >
                        Enable Media Flags Now
                      </button>
                    )}
                  </div>
                )}

                <div className="pt-2 space-y-1.5">
                  <div className="text-xs font-medium text-[#6b7280]">
                    Test pages:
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
                  Live signals from browser_window.cpp &amp; wpe_bridge.cpp
                </div>
              </div>
              <button
                type="button"
                onClick={() => setEvents([])}
                className="text-xs text-[#8b949e] hover:text-[#e6edf3] transition-colors cursor-pointer"
              >
                Clear
              </button>
            </div>

            <div className="divide-y divide-[#1f242c] max-h-[450px] overflow-y-auto font-mono text-[11px]">
              {events.length === 0 ? (
                <div className="p-6 text-center text-[#7d8590] font-sans text-xs">
                  Scroll the Facebook demo, adjust Cap, or toggle Media: ON to observe WPE backend calls.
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
