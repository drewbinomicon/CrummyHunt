import React, { useMemo, useState } from 'react';
import { ArrowUpRight, Check, Copy } from 'lucide-react';
import { DISTRO_PROFILES, DistroProfile, LOW_RAM_SETTINGS } from '../data/projectFiles';

interface BuildGuideProps {
  onJumpToSource: (filePath: string, searchToken: string) => void;
}

export const BuildGuide: React.FC<BuildGuideProps> = ({ onJumpToSource }) => {
  const [distroId, setDistroId] = useState<DistroProfile['id']>('ubuntu24');
  const [noCompositing, setNoCompositing] = useState(true);
  const [shmOnly, setShmOnly] = useState(false);
  const [persistent, setPersistent] = useState(false);
  const [warnMb, setWarnMb] = useState(188);
  const [memLimitMb, setMemLimitMb] = useState(384);
  const [width, setWidth] = useState(1024);
  const [height, setHeight] = useState(720);
  const [startUrl, setStartUrl] = useState('https://lite.duckduckgo.com/lite/');
  const [copiedId, setCopiedId] = useState<string | null>(null);

  const activeDistro = useMemo(
    () => DISTRO_PROFILES.find((d) => d.id === distroId) ?? DISTRO_PROFILES[0],
    [distroId]
  );

  const cmakeCmd = `unzip crummium_wpe.zip && cd crummium_wpe
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"`;

  const runCmd = useMemo(() => {
    const parts = ['./build/crummium_wpe'];
    if (noCompositing) parts.push('--no-compositing');
    if (shmOnly) parts.push('--shm-only');
    if (persistent) parts.push('--persistent');
    if (warnMb !== 188) parts.push(`--warn-mb ${warnMb}`);
    if (memLimitMb !== 384) parts.push(`--mem-limit-mb ${memLimitMb}`);
    if (width !== 1024) parts.push(`--width ${width}`);
    if (height !== 720) parts.push(`--height ${height}`);
    if (startUrl.trim()) parts.push(startUrl.trim());
    return parts.join(' ');
  }, [noCompositing, shmOnly, persistent, warnMb, memLimitMb, width, height, startUrl]);

  const copyText = async (id: string, text: string) => {
    try {
      await navigator.clipboard.writeText(text);
      setCopiedId(id);
      window.setTimeout(() => setCopiedId(null), 1800);
    } catch {
      // Clipboard blocked
    }
  };

  return (
    <div className="flex-1 overflow-y-auto bg-[#0d1117]">
      <div className="max-w-[1180px] mx-auto px-6 py-8 space-y-10">
        {/* Section 1: Target Platform Dependencies */}
        <section className="space-y-4">
          <div className="flex flex-col md:flex-row md:items-end justify-between gap-4">
            <div>
              <h1 className="text-xl font-semibold text-[#f0f6fc] tracking-tight">
                Ubuntu, Debian & Armbian Build Setup
              </h1>
              <p className="text-sm text-[#8b949e] mt-1">
                Zero GTK, GDK, or Wayland UI dependencies. CMake resolves WPE WebKit 2.0 or 1.1 and FLTK 1.3 or 1.4 automatically.
              </p>
            </div>

            <div className="inline-flex items-center p-1 bg-[#161b22] border border-[#262c36] rounded-lg shrink-0">
              {DISTRO_PROFILES.map((profile) => {
                const active = profile.id === distroId;
                return (
                  <button
                    key={profile.id}
                    type="button"
                    onClick={() => setDistroId(profile.id)}
                    className={`px-3 py-1.5 text-xs font-medium rounded-md transition-colors whitespace-nowrap shrink-0 ${
                      active
                        ? 'bg-[#262c36] text-[#f0f6fc]'
                        : 'text-[#8b949e] hover:text-[#e6edf3]'
                    }`}
                  >
                    {profile.label}
                  </button>
                );
              })}
            </div>
          </div>

          <div className="grid grid-cols-1 lg:grid-cols-2 gap-5">
            {/* Step 1: apt install */}
            <div className="border border-[#262c36] rounded-lg bg-[#11161d] overflow-hidden flex flex-col">
              <div className="px-4 py-3 border-b border-[#262c36] flex items-center justify-between gap-3">
                <div>
                  <div className="text-xs font-semibold text-[#f0f6fc]">
                    1. Install development libraries
                  </div>
                  <div className="text-[11px] text-[#8b949e] mt-0.5">
                    {activeDistro.arch} · {activeDistro.wpeApi} · {activeDistro.fltkPkg}
                  </div>
                </div>
                <button
                  type="button"
                  onClick={() => copyText('apt', activeDistro.aptCommand)}
                  className="inline-flex items-center gap-1.5 px-2.5 py-1 rounded border border-[#30363d] bg-[#161b22] hover:bg-[#21262d] text-xs text-[#e6edf3] transition-colors whitespace-nowrap shrink-0"
                >
                  {copiedId === 'apt' ? (
                    <>
                      <Check className="w-3.5 h-3.5 text-[#3fb950]" />
                      Copied
                    </>
                  ) : (
                    <>
                      <Copy className="w-3.5 h-3.5 text-[#8b949e]" />
                      Copy
                    </>
                  )}
                </button>
              </div>
              <pre className="p-4 text-xs font-mono text-[#c9d1d9] overflow-x-auto leading-relaxed flex-1">
                {activeDistro.aptCommand}
              </pre>
              <div className="px-4 py-2.5 border-t border-[#262c36] bg-[#0d1117]/60 text-xs text-[#8b949e]">
                {activeDistro.notes}
              </div>
            </div>

            {/* Step 2: CMake build */}
            <div className="border border-[#262c36] rounded-lg bg-[#11161d] overflow-hidden flex flex-col">
              <div className="px-4 py-3 border-b border-[#262c36] flex items-center justify-between gap-3">
                <div>
                  <div className="text-xs font-semibold text-[#f0f6fc]">
                    2. Configure & compile C++17 binary
                  </div>
                  <div className="text-[11px] text-[#8b949e] mt-0.5">
                    Out-of-source Release build · Standard C++17
                  </div>
                </div>
                <button
                  type="button"
                  onClick={() => copyText('cmake', cmakeCmd)}
                  className="inline-flex items-center gap-1.5 px-2.5 py-1 rounded border border-[#30363d] bg-[#161b22] hover:bg-[#21262d] text-xs text-[#e6edf3] transition-colors whitespace-nowrap shrink-0"
                >
                  {copiedId === 'cmake' ? (
                    <>
                      <Check className="w-3.5 h-3.5 text-[#3fb950]" />
                      Copied
                    </>
                  ) : (
                    <>
                      <Copy className="w-3.5 h-3.5 text-[#8b949e]" />
                      Copy
                    </>
                  )}
                </button>
              </div>
              <pre className="p-4 text-xs font-mono text-[#c9d1d9] overflow-x-auto leading-relaxed flex-1">
                {cmakeCmd}
              </pre>
              <div className="px-4 py-2.5 border-t border-[#262c36] bg-[#0d1117]/60 text-xs text-[#8b949e]">
                Or run <code className="font-mono text-[#e6edf3]">./scripts/install_deps.sh</code> inside the extracted folder to auto-detect packages and build in one command.
              </div>
            </div>
          </div>
        </section>

        {/* Section 2: Interactive Runtime Flag Builder */}
        <section className="space-y-4">
          <div>
            <h2 className="text-base font-semibold text-[#f0f6fc]">
              Runtime Launch Builder
            </h2>
            <p className="text-xs text-[#8b949e] mt-0.5">
              Toggle low-RAM flags and transport overrides to compose the exact command for X11/XLibre or Wayland.
            </p>
          </div>

          <div className="border border-[#262c36] rounded-lg bg-[#11161d] p-5 space-y-5">
            <div className="grid grid-cols-1 md:grid-cols-3 gap-4">
              <label className="flex items-start gap-2.5 cursor-pointer">
                <input
                  type="checkbox"
                  checked={noCompositing}
                  onChange={(e) => setNoCompositing(e.target.checked)}
                  className="mt-0.5 rounded border-[#30363d] bg-[#0d1117] accent-[#3b82f6]"
                />
                <div>
                  <div className="text-xs font-mono text-[#e6edf3]">--no-compositing</div>
                  <div className="text-[11px] text-[#8b949e] mt-0.5">
                    Sets WEBKIT_DISABLE_COMPOSITING_MODE=1 before WebKit starts.
                  </div>
                </div>
              </label>

              <label className="flex items-start gap-2.5 cursor-pointer">
                <input
                  type="checkbox"
                  checked={shmOnly}
                  onChange={(e) => setShmOnly(e.target.checked)}
                  className="mt-0.5 rounded border-[#30363d] bg-[#0d1117] accent-[#3b82f6]"
                />
                <div>
                  <div className="text-xs font-mono text-[#e6edf3]">--shm-only</div>
                  <div className="text-[11px] text-[#8b949e] mt-0.5">
                    Forces SHM buffer export and disables DMA-BUF renderer (X11/GLX safe).
                  </div>
                </div>
              </label>

              <label className="flex items-start gap-2.5 cursor-pointer">
                <input
                  type="checkbox"
                  checked={persistent}
                  onChange={(e) => setPersistent(e.target.checked)}
                  className="mt-0.5 rounded border-[#30363d] bg-[#0d1117] accent-[#3b82f6]"
                />
                <div>
                  <div className="text-xs font-mono text-[#e6edf3]">--persistent</div>
                  <div className="text-[11px] text-[#8b949e] mt-0.5">
                    Opt out of default ephemeral WebKit context to persist cookies.
                  </div>
                </div>
              </label>
            </div>

            <div className="grid grid-cols-1 md:grid-cols-5 gap-4 pt-2 border-t border-[#262c36]">
              <div>
                <label className="block text-[11px] text-[#8b949e] mb-1">
                  RAM warn cap (MB)
                </label>
                <input
                  type="number"
                  min={64}
                  max={2048}
                  step={25}
                  value={warnMb}
                  onChange={(e) => setWarnMb(Math.max(64, Number(e.target.value) || 188))}
                  className="w-full bg-[#0d1117] border border-[#262c36] rounded-md px-2.5 py-1.5 text-xs font-mono tabular-nums text-[#e6edf3] focus:outline-none focus:border-[#3b82f6]"
                />
              </div>

              <div>
                <label className="block text-[11px] text-[#8b949e] mb-1">
                  Hard pressure cap (MB)
                </label>
                <input
                  type="number"
                  min={64}
                  max={2048}
                  step={32}
                  value={memLimitMb}
                  onChange={(e) => setMemLimitMb(Math.max(64, Number(e.target.value) || 384))}
                  className="w-full bg-[#0d1117] border border-[#262c36] rounded-md px-2.5 py-1.5 text-xs font-mono tabular-nums text-[#e6edf3] focus:outline-none focus:border-[#3b82f6]"
                />
              </div>

              <div>
                <label className="block text-[11px] text-[#8b949e] mb-1">
                  Width (px)
                </label>
                <input
                  type="number"
                  min={360}
                  max={3840}
                  step={16}
                  value={width}
                  onChange={(e) => setWidth(Math.max(360, Number(e.target.value) || 1024))}
                  className="w-full bg-[#0d1117] border border-[#262c36] rounded-md px-2.5 py-1.5 text-xs font-mono tabular-nums text-[#e6edf3] focus:outline-none focus:border-[#3b82f6]"
                />
              </div>

              <div>
                <label className="block text-[11px] text-[#8b949e] mb-1">
                  Height (px)
                </label>
                <input
                  type="number"
                  min={240}
                  max={2160}
                  step={16}
                  value={height}
                  onChange={(e) => setHeight(Math.max(240, Number(e.target.value) || 720))}
                  className="w-full bg-[#0d1117] border border-[#262c36] rounded-md px-2.5 py-1.5 text-xs font-mono tabular-nums text-[#e6edf3] focus:outline-none focus:border-[#3b82f6]"
                />
              </div>

              <div>
                <label className="block text-[11px] text-[#8b949e] mb-1">
                  Initial URL
                </label>
                <input
                  type="text"
                  value={startUrl}
                  onChange={(e) => setStartUrl(e.target.value)}
                  className="w-full bg-[#0d1117] border border-[#262c36] rounded-md px-2.5 py-1.5 text-xs font-mono text-[#e6edf3] focus:outline-none focus:border-[#3b82f6]"
                />
              </div>
            </div>

            <div className="flex items-center justify-between gap-3 bg-[#0d1117] border border-[#262c36] rounded-md px-3.5 py-2.5">
              <code className="text-xs font-mono text-[#79c0ff] overflow-x-auto whitespace-nowrap">
                {runCmd}
              </code>
              <button
                type="button"
                onClick={() => copyText('run', runCmd)}
                className="inline-flex items-center gap-1.5 px-2.5 py-1 rounded border border-[#30363d] bg-[#161b22] hover:bg-[#21262d] text-xs text-[#e6edf3] transition-colors whitespace-nowrap shrink-0"
              >
                {copiedId === 'run' ? (
                  <>
                    <Check className="w-3.5 h-3.5 text-[#3fb950]" />
                    Copied
                  </>
                ) : (
                  <>
                    <Copy className="w-3.5 h-3.5 text-[#8b949e]" />
                    Copy
                  </>
                )}
              </button>
            </div>
          </div>
        </section>

        {/* Section 3: Aggressive Low-RAM WebKit Enforcement Table */}
        <section className="space-y-4">
          <div>
            <h2 className="text-base font-semibold text-[#f0f6fc]">
              Low-RAM WebKit Configuration Matrix
            </h2>
            <p className="text-xs text-[#8b949e] mt-0.5">
              Every mandatory memory-saving knob wired into the codebase. Select any row to inspect its implementation line.
            </p>
          </div>

          <div className="border border-[#262c36] rounded-lg overflow-hidden bg-[#11161d]">
            <div className="overflow-x-auto">
              <table className="w-full text-left border-collapse">
                <thead>
                  <tr className="border-b border-[#262c36] bg-[#161b22] text-[11px] font-medium text-[#8b949e]">
                    <th className="py-2.5 px-4">Setting</th>
                    <th className="py-2.5 px-4">Enforced Value</th>
                    <th className="py-2.5 px-4">Scope</th>
                    <th className="py-2.5 px-4">Memory / CPU Effect</th>
                    <th className="py-2.5 px-4 text-right">Source</th>
                  </tr>
                </thead>
                <tbody className="divide-y divide-[#1f242c] text-xs">
                  {LOW_RAM_SETTINGS.map((row) => (
                    <tr
                      key={row.key}
                      className="hover:bg-[#161b22]/80 transition-colors"
                    >
                      <td className="py-2.5 px-4 font-mono text-[#e6edf3] whitespace-nowrap">
                        {row.key}
                      </td>
                      <td className="py-2.5 px-4 font-mono text-[#79c0ff] whitespace-nowrap">
                        {row.value}
                      </td>
                      <td className="py-2.5 px-4 text-[#8b949e] whitespace-nowrap">
                        {row.scope}
                      </td>
                      <td className="py-2.5 px-4 text-[#c9d1d9]">
                        {row.impact}
                      </td>
                      <td className="py-2.5 px-4 text-right whitespace-nowrap">
                        <button
                          type="button"
                          onClick={() => onJumpToSource(row.file, row.searchToken)}
                          className="inline-flex items-center gap-1 text-xs font-mono text-[#3b82f6] hover:underline"
                        >
                          {row.file}
                          <ArrowUpRight className="w-3 h-3" />
                        </button>
                      </td>
                    </tr>
                  ))}
                </tbody>
              </table>
            </div>
          </div>
        </section>
      </div>
    </div>
  );
};
