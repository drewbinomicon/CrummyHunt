import React from 'react';
import { ArrowUpRight } from 'lucide-react';

interface ArchitectureViewProps {
  onJumpToSource: (filePath: string, searchToken: string) => void;
}

export const ArchitectureView: React.FC<ArchitectureViewProps> = ({ onJumpToSource }) => {
  return (
    <div className="flex-1 overflow-y-auto bg-[#0d1117]">
      <div className="max-w-[1180px] mx-auto px-6 py-8 space-y-10">
        <div>
          <h1 className="text-xl font-semibold text-[#f0f6fc] tracking-tight">
            Display-Server-Agnostic Architecture
          </h1>
          <p className="text-sm text-[#8b949e] mt-1 max-w-3xl">
            CrummyHunt isolates WPE WebKit behind an exportable offscreen backend so the FLTK desktop shell never links GTK, GDK, or Wayland windowing protocols.
          </p>
        </div>

        {/* Pipeline SVG Diagram */}
        <div className="border border-[#262c36] rounded-lg bg-[#11161d] p-6 overflow-x-auto">
          <svg
            viewBox="0 0 1060 320"
            className="w-full min-w-[760px] h-auto"
            role="img"
            aria-label="CrummyHunt dataflow from FLTK window through OpenGL viewport and WPEBackend-fdo to WebKitWebProcess"
          >
            <defs>
              <marker id="arrow-blue" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse">
                <path d="M 0 1 L 10 5 L 0 9 z" fill="#3b82f6" />
              </marker>
              <marker id="arrow-muted" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse">
                <path d="M 0 1 L 10 5 L 0 9 z" fill="#7d8590" />
              </marker>
            </defs>

            {/* Box 1: FLTK Shell */}
            <rect x="20" y="34" width="220" height="248" rx="6" fill="#0d1117" stroke="#30363d" strokeWidth="1.2" />
            <text x="36" y="62" fill="#f0f6fc" fontSize="13" fontWeight="600" fontFamily="Plus Jakarta Sans, sans-serif">
              FLTK 1.3 / 1.4 UI Shell
            </text>
            <text x="36" y="81" fill="#8b949e" fontSize="11" fontFamily="JetBrains Mono, monospace">
              BrowserWindow : Fl_Double_Window
            </text>
            <line x1="36" y1="96" x2="224" y2="96" stroke="#262c36" />
            <text x="36" y="118" fill="#c9d1d9" fontSize="11.5" fontFamily="Plus Jakarta Sans, sans-serif">
              Toolbar: Back, Forward, Reload, URL
            </text>
            <text x="36" y="140" fill="#c9d1d9" fontSize="11.5" fontFamily="Plus Jakarta Sans, sans-serif">
              Native X11/XLibre or Wayland surface
            </text>
            <text x="36" y="162" fill="#c9d1d9" fontSize="11.5" fontFamily="Plus Jakarta Sans, sans-serif">
              Fl::add_timeout GLib main pump
            </text>
            <rect x="36" y="186" width="188" height="78" rx="4" fill="#161b22" stroke="#262c36" />
            <text x="48" y="208" fill="#79c0ff" fontSize="11.5" fontWeight="500" fontFamily="JetBrains Mono, monospace">
              CrummyGlViewport
            </text>
            <text x="48" y="227" fill="#8b949e" fontSize="11" fontFamily="JetBrains Mono, monospace">
              Fl_Gl_Window (GL quad)
            </text>
            <text x="48" y="246" fill="#8b949e" fontSize="11" fontFamily="JetBrains Mono, monospace">
              KeyMapper (xkbcommon)
            </text>

            {/* Box 2: WpeBridge */}
            <rect x="360" y="34" width="290" height="248" rx="6" fill="#0d1117" stroke="#30363d" strokeWidth="1.2" />
            <text x="376" y="62" fill="#f0f6fc" fontSize="13" fontWeight="600" fontFamily="Plus Jakarta Sans, sans-serif">
              WpeBridge (libwpe + FDO)
            </text>
            <text x="376" y="81" fill="#8b949e" fontSize="11" fontFamily="JetBrains Mono, monospace">
              wpe_view_backend_exportable_fdo
            </text>
            <line x1="376" y1="96" x2="634" y2="96" stroke="#262c36" />

            <rect x="376" y="110" width="258" height="68" rx="4" fill="#161b22" stroke="#262c36" />
            <text x="388" y="130" fill="#79c0ff" fontSize="11.5" fontWeight="500" fontFamily="JetBrains Mono, monospace">
              Path A: EGLImage Zero-Copy
            </text>
            <text x="388" y="149" fill="#8b949e" fontSize="11" fontFamily="JetBrains Mono, monospace">
              export_fdo_egl_image -&gt;
            </text>
            <text x="388" y="165" fill="#8b949e" fontSize="11" fontFamily="JetBrains Mono, monospace">
              glEGLImageTargetTexture2DOES
            </text>

            <rect x="376" y="192" width="258" height="72" rx="4" fill="#161b22" stroke="#262c36" />
            <text x="388" y="212" fill="#ffa657" fontSize="11.5" fontWeight="500" fontFamily="JetBrains Mono, monospace">
              Path B: SHM Buffer Fallback
            </text>
            <text x="388" y="231" fill="#8b949e" fontSize="11" fontFamily="JetBrains Mono, monospace">
              export_shm_buffer (BGRA-&gt;RGBA) -&gt;
            </text>
            <text x="388" y="248" fill="#8b949e" fontSize="11" fontFamily="JetBrains Mono, monospace">
              glTexSubImage2D (X11/GLX safe)
            </text>

            {/* Box 3: WPE WebKit Engine */}
            <rect x="760" y="34" width="280" height="248" rx="6" fill="#0d1117" stroke="#30363d" strokeWidth="1.2" />
            <text x="776" y="62" fill="#f0f6fc" fontSize="13" fontWeight="600" fontFamily="Plus Jakarta Sans, sans-serif">
              WPE WebKit (Low-RAM)
            </text>
            <text x="776" y="81" fill="#8b949e" fontSize="11" fontFamily="JetBrains Mono, monospace">
              Single WebKitWebView + WebProcess
            </text>
            <line x1="776" y1="96" x2="1024" y2="96" stroke="#262c36" />
            <text x="776" y="120" fill="#c9d1d9" fontSize="11.5" fontFamily="JetBrains Mono, monospace">
              DOCUMENT_VIEWER cache model
            </text>
            <text x="776" y="143" fill="#c9d1d9" fontSize="11.5" fontFamily="JetBrains Mono, monospace">
              Ephemeral session / context
            </text>
            <text x="776" y="166" fill="#c9d1d9" fontSize="11.5" fontFamily="JetBrains Mono, monospace">
              SHARED_SECONDARY_PROCESS
            </text>
            <text x="776" y="189" fill="#c9d1d9" fontSize="11.5" fontFamily="JetBrains Mono, monospace">
              MemoryPressureSettings (192MB)
            </text>
            <text x="776" y="212" fill="#c9d1d9" fontSize="11.5" fontFamily="JetBrains Mono, monospace">
              WebGL / WebAudio / MSE = FALSE
            </text>
            <text x="776" y="235" fill="#c9d1d9" fontSize="11.5" fontFamily="JetBrains Mono, monospace">
              HW_ACCEL_POLICY_NEVER
            </text>
            <text x="776" y="258" fill="#8b949e" fontSize="11" fontFamily="JetBrains Mono, monospace">
              Clean terminate on window close
            </text>

            {/* Arrows between Box 1 & Box 2 */}
            <line x1="240" y1="215" x2="356" y2="215" stroke="#3b82f6" strokeWidth="1.5" markerEnd="url(#arrow-blue)" />
            <text x="298" y="206" textAnchor="middle" fill="#8b949e" fontSize="10.5" fontFamily="JetBrains Mono, monospace">
              FLTK events
            </text>

            <line x1="360" y1="145" x2="244" y2="145" stroke="#7d8590" strokeWidth="1.5" markerEnd="url(#arrow-muted)" />
            <text x="302" y="136" textAnchor="middle" fill="#8b949e" fontSize="10.5" fontFamily="JetBrains Mono, monospace">
              EGL / SHM frame
            </text>

            {/* Arrows between Box 2 & Box 3 */}
            <line x1="650" y1="145" x2="756" y2="145" stroke="#3b82f6" strokeWidth="1.5" markerEnd="url(#arrow-blue)" />
            <text x="703" y="136" textAnchor="middle" fill="#8b949e" fontSize="10.5" fontFamily="JetBrains Mono, monospace">
              dispatch_*
            </text>

            <line x1="760" y1="215" x2="654" y2="215" stroke="#7d8590" strokeWidth="1.5" markerEnd="url(#arrow-muted)" />
            <text x="707" y="206" textAnchor="middle" fill="#8b949e" fontSize="10.5" fontFamily="JetBrains Mono, monospace">
              commit buffer
            </text>
          </svg>
        </div>

        {/* Technical Breakdown Columns */}
        <div className="grid grid-cols-1 md:grid-cols-2 gap-6">
          <div className="border border-[#262c36] rounded-lg bg-[#11161d] p-5 space-y-3">
            <div className="flex items-center justify-between">
              <h2 className="text-sm font-semibold text-[#f0f6fc]">
                01. Automatic X11/GLX vs Wayland/EGL Bridge
              </h2>
              <button
                type="button"
                onClick={() => onJumpToSource('src/gl_viewport.cpp', 'eglGetCurrentDisplay')}
                className="inline-flex items-center gap-1 text-xs font-mono text-[#3b82f6] hover:underline"
              >
                gl_viewport.cpp
                <ArrowUpRight className="w-3 h-3" />
              </button>
            </div>
            <p className="text-xs text-[#8b949e] leading-relaxed">
              On Wayland (FLTK 1.4) or EGL-backed X11 sessions, <code className="font-mono text-[#c9d1d9]">Fl_Gl_Window</code> creates an active EGL context, so <code className="font-mono text-[#c9d1d9]">eglGetCurrentDisplay()</code> returns a live display and WPE exports zero-copy <code className="font-mono text-[#c9d1d9]">EGLImageKHR</code> surfaces directly into our GL texture via <code className="font-mono text-[#c9d1d9]">glEGLImageTargetTexture2DOES</code>.
            </p>
            <p className="text-xs text-[#8b949e] leading-relaxed">
              When FLTK runs on classic X11 / XLibre GLX (where no EGL context is bound), <code className="font-mono text-[#c9d1d9]">WpeBridge</code> automatically falls back to <code className="font-mono text-[#c9d1d9]">wpe_view_backend_exportable_fdo_create</code> and uploads SHM RGBA frames via <code className="font-mono text-[#c9d1d9]">glTexSubImage2D</code>.
            </p>
          </div>

          <div className="border border-[#262c36] rounded-lg bg-[#11161d] p-5 space-y-3">
            <div className="flex items-center justify-between">
              <h2 className="text-sm font-semibold text-[#f0f6fc]">
                02. Frame Pacing & Zero Buffer Leaks
              </h2>
              <button
                type="button"
                onClick={() => onJumpToSource('src/wpe_bridge.cpp', 'notify_frame_displayed')}
                className="inline-flex items-center gap-1 text-xs font-mono text-[#3b82f6] hover:underline"
              >
                wpe_bridge.cpp
                <ArrowUpRight className="w-3 h-3" />
              </button>
            </div>
            <p className="text-xs text-[#8b949e] leading-relaxed">
              WPEBackend-fdo requires every exported frame to be acknowledged with <code className="font-mono text-[#c9d1d9]">wpe_view_backend_exportable_fdo_dispatch_frame_complete</code> and superseded EGL images to be explicitly released.
            </p>
            <p className="text-xs text-[#8b949e] leading-relaxed">
              <code className="font-mono text-[#c9d1d9]">WpeBridge</code> holds only one active and one pending image slot, drops unconsumed frames cleanly if WPE outpaces FLTK redraws, and calls <code className="font-mono text-[#c9d1d9]">notify_frame_displayed()</code> immediately after drawing the textured quad.
            </p>
          </div>

          <div className="border border-[#262c36] rounded-lg bg-[#11161d] p-5 space-y-3">
            <div className="flex items-center justify-between">
              <h2 className="text-sm font-semibold text-[#f0f6fc]">
                03. Non-Blocking GLib Pump inside FLTK
              </h2>
              <button
                type="button"
                onClick={() => onJumpToSource('src/main.cpp', 'glib_pump_timeout')}
                className="inline-flex items-center gap-1 text-xs font-mono text-[#3b82f6] hover:underline"
              >
                main.cpp
                <ArrowUpRight className="w-3 h-3" />
              </button>
            </div>
            <p className="text-xs text-[#8b949e] leading-relaxed">
              WPE WebKit relies on GLib's default <code className="font-mono text-[#c9d1d9]">GMainContext</code> for IPC, networking, and timers. Rather than running a blocking GLib loop or fighting thread ownership, <code className="font-mono text-[#c9d1d9]">main.cpp</code> registers a lightweight FLTK timeout callback that drains up to 64 pending GLib events per tick using <code className="font-mono text-[#c9d1d9]">g_main_context_iteration(nullptr, FALSE)</code>.
            </p>
            <p className="text-xs text-[#8b949e] leading-relaxed">
              When active bursts arrive, the timer tightens to 4ms; when idle, it relaxes to 10ms so idle CPU remains near zero.
            </p>
          </div>

          <div className="border border-[#262c36] rounded-lg bg-[#11161d] p-5 space-y-3">
            <div className="flex items-center justify-between">
              <h2 className="text-sm font-semibold text-[#f0f6fc]">
                04. Deterministic Teardown & Process Cleanup
              </h2>
              <button
                type="button"
                onClick={() => onJumpToSource('src/wpe_bridge.cpp', 'WpeBridge::shutdown')}
                className="inline-flex items-center gap-1 text-xs font-mono text-[#3b82f6] hover:underline"
              >
                wpe_bridge.cpp
                <ArrowUpRight className="w-3 h-3" />
              </button>
            </div>
            <p className="text-xs text-[#8b949e] leading-relaxed">
              Both window close events and POSIX <code className="font-mono text-[#c9d1d9]">SIGINT</code> / <code className="font-mono text-[#c9d1d9]">SIGTERM</code> signals route into <code className="font-mono text-[#c9d1d9]">BrowserWindow::shutdown_and_close()</code>.
            </p>
            <p className="text-xs text-[#8b949e] leading-relaxed">
              It releases GL textures and pending EGL images, calls <code className="font-mono text-[#c9d1d9]">webkit_web_view_terminate_web_process</code>, unrefs the view, settings, session, and context, drains final GLib IPC messages, and destroys the FDO backend—preventing orphaned <code className="font-mono text-[#c9d1d9]">WebKitWebProcess</code> processes.
            </p>
          </div>
        </div>
      </div>
    </div>
  );
};
