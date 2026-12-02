import React, { useEffect, useMemo, useRef, useState } from 'react';
import { Check, Copy, FileCode2, Search, X } from 'lucide-react';
import { PROJECT_FILES, ProjectFile } from '../data/projectFiles';
import { highlightLine } from '../utils/highlight';

interface SourceExplorerProps {
  selectedPath: string;
  onSelectPath: (path: string) => void;
  highlightToken?: string | null;
  onClearHighlightToken?: () => void;
}

const GROUPS: ProjectFile['group'][] = [
  'Core WPE Bridge',
  'FLTK UI Shell',
  'Input Mapping',
  'Build & Docs',
];

export const SourceExplorer: React.FC<SourceExplorerProps> = ({
  selectedPath,
  onSelectPath,
  highlightToken,
  onClearHighlightToken,
}) => {
  const [searchQuery, setSearchQuery] = useState('');
  const [copiedPath, setCopiedPath] = useState<string | null>(null);
  const codeContainerRef = useRef<HTMLDivElement | null>(null);

  const activeFile = useMemo(
    () => PROJECT_FILES.find((f) => f.path === selectedPath) ?? PROJECT_FILES[0],
    [selectedPath]
  );

  const lines = useMemo(() => activeFile.content.split('\n'), [activeFile]);

  const highlightedLineIndex = useMemo(() => {
    if (!highlightToken) return -1;
    return lines.findIndex((l) => l.includes(highlightToken));
  }, [lines, highlightToken]);

  useEffect(() => {
    if (highlightedLineIndex >= 0 && codeContainerRef.current) {
      const target = codeContainerRef.current.querySelector(
        `[data-line="${highlightedLineIndex + 1}"]`
      );
      if (target) {
        target.scrollIntoView({ behavior: 'smooth', block: 'center' });
      }
    } else if (codeContainerRef.current) {
      codeContainerRef.current.scrollTop = 0;
    }
  }, [activeFile.path, highlightedLineIndex]);

  const searchMatches = useMemo(() => {
    const q = searchQuery.trim().toLowerCase();
    if (q.length < 2) return [];
    const results: Array<{ file: ProjectFile; lineNo: number; text: string }> = [];
    for (const file of PROJECT_FILES) {
      const fileLines = file.content.split('\n');
      for (let i = 0; i < fileLines.length; i++) {
        if (fileLines[i].toLowerCase().includes(q)) {
          results.push({
            file,
            lineNo: i + 1,
            text: fileLines[i].trim(),
          });
          if (results.length >= 60) return results;
        }
      }
    }
    return results;
  }, [searchQuery]);

  const handleCopyFile = async () => {
    try {
      await navigator.clipboard.writeText(activeFile.content);
      setCopiedPath(activeFile.path);
      window.setTimeout(() => setCopiedPath(null), 1800);
    } catch {
      // Clipboard API unavailable in restricted frames
    }
  };

  const totalLines = useMemo(
    () => PROJECT_FILES.reduce((sum, f) => sum + f.lines, 0),
    []
  );

  return (
    <div className="flex flex-1 min-h-0 overflow-hidden">
      {/* Left Sidebar: File Tree & Cross-File Search */}
      <aside className="w-[210px] lg:w-[264px] shrink-0 border-r border-[#262c36] bg-[#11161d] flex flex-col min-h-0">
        <div className="p-3 border-b border-[#262c36]">
          <div className="relative">
            <Search className="w-3.5 h-3.5 text-[#7d8590] absolute left-2.5 top-1/2 -translate-y-1/2 pointer-events-none" />
            <input
              type="text"
              value={searchQuery}
              onChange={(e) => setSearchQuery(e.target.value)}
              placeholder="Search symbols across files"
              aria-label="Search symbols across project files"
              className="w-full bg-[#0d1117] border border-[#262c36] rounded-md pl-8 pr-7 py-1.5 text-xs text-[#e6edf3] placeholder-[#7d8590] focus:outline-none focus:border-[#3b82f6] transition-colors"
            />
            {searchQuery && (
              <button
                type="button"
                onClick={() => setSearchQuery('')}
                aria-label="Clear search"
                className="absolute right-2 top-1/2 -translate-y-1/2 text-[#7d8590] hover:text-[#e6edf3]"
              >
                <X className="w-3.5 h-3.5" />
              </button>
            )}
          </div>
          <div className="mt-2 flex items-center justify-between text-[11px] text-[#7d8590] tabular-nums">
            <span>{PROJECT_FILES.length} files</span>
            <span>{totalLines.toLocaleString()} lines</span>
          </div>
        </div>

        <div className="flex-1 overflow-y-auto py-2">
          {searchQuery.trim().length >= 2 ? (
            <div className="px-2 space-y-1">
              <div className="px-2 py-1 text-[11px] font-medium text-[#7d8590] tabular-nums">
                {searchMatches.length === 0
                  ? 'No symbol matches found'
                  : `${searchMatches.length} matches`}
              </div>
              {searchMatches.map((m, idx) => (
                <button
                  key={`${m.file.path}-${m.lineNo}-${idx}`}
                  type="button"
                  onClick={() => {
                    onSelectPath(m.file.path);
                    setSearchQuery('');
                  }}
                  className="w-full text-left px-2 py-1.5 rounded hover:bg-[#1c232d] transition-colors"
                >
                  <div className="flex items-center justify-between gap-2 text-xs text-[#e6edf3]">
                    <span className="truncate font-mono">{m.file.path}</span>
                    <span className="text-[11px] text-[#7d8590] font-mono tabular-nums shrink-0">
                      :{m.lineNo}
                    </span>
                  </div>
                  <div className="text-[11px] text-[#8b949e] font-mono truncate mt-0.5">
                    {m.text}
                  </div>
                </button>
              ))}
            </div>
          ) : (
            <div className="space-y-4 px-2">
              {GROUPS.map((group) => {
                const groupFiles = PROJECT_FILES.filter((f) => f.group === group);
                return (
                  <div key={group}>
                    <div className="px-2 pb-1 text-[11px] font-medium text-[#7d8590]">
                      {group}
                    </div>
                    <div className="space-y-0.5">
                      {groupFiles.map((file) => {
                        const isActive = file.path === activeFile.path;
                        return (
                          <button
                            key={file.path}
                            type="button"
                            onClick={() => {
                              onClearHighlightToken?.();
                              onSelectPath(file.path);
                            }}
                            className={`w-full flex items-center justify-between gap-2 px-2 py-1.5 rounded-md text-left transition-colors ${
                              isActive
                                ? 'bg-[#1c2533] text-[#f0f6fc]'
                                : 'text-[#9ea7b3] hover:bg-[#181f29] hover:text-[#e6edf3]'
                            }`}
                          >
                            <span className="flex items-center gap-2 min-w-0">
                              <FileCode2
                                className={`w-3.5 h-3.5 shrink-0 ${
                                  isActive ? 'text-[#3b82f6]' : 'text-[#6e7681]'
                                }`}
                              />
                              <span className="text-xs font-mono truncate">
                                {file.path}
                              </span>
                            </span>
                            <span className="text-[11px] text-[#6e7681] font-mono tabular-nums shrink-0">
                              {file.lines}
                            </span>
                          </button>
                        );
                      })}
                    </div>
                  </div>
                );
              })}
            </div>
          )}
        </div>
      </aside>

      {/* Main Code Pane */}
      <section className="flex-1 flex flex-col min-w-0 min-h-0 bg-[#0d1117]">
        <div className="px-5 py-3 border-b border-[#262c36] bg-[#11161d] flex items-center justify-between gap-4 shrink-0">
          <div className="min-w-0">
            <div className="flex items-center gap-2 text-sm font-mono font-medium text-[#f0f6fc]">
              <span className="truncate">crummium_wpe/{activeFile.path}</span>
              <span className="text-[#484f58]" aria-hidden="true">·</span>
              <span className="text-xs font-sans font-normal text-[#8b949e] tabular-nums shrink-0">
                {activeFile.lines} lines
              </span>
            </div>
            <p className="text-xs text-[#8b949e] mt-0.5 truncate">
              {activeFile.summary}
            </p>
          </div>

          <button
            type="button"
            onClick={handleCopyFile}
            className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-md border border-[#30363d] bg-[#161b22] hover:bg-[#21262d] text-xs font-medium text-[#e6edf3] transition-colors whitespace-nowrap shrink-0"
          >
            {copiedPath === activeFile.path ? (
              <>
                <Check className="w-3.5 h-3.5 text-[#3fb950]" />
                Copied
              </>
            ) : (
              <>
                <Copy className="w-3.5 h-3.5 text-[#8b949e]" />
                Copy file
              </>
            )}
          </button>
        </div>

        <div
          ref={codeContainerRef}
          className="flex-1 overflow-auto font-mono text-[12.5px] leading-[1.6]"
        >
          <table className="w-full border-collapse">
            <tbody>
              {lines.map((line, idx) => {
                const lineNumber = idx + 1;
                const isTarget = idx === highlightedLineIndex;
                return (
                  <tr
                    key={lineNumber}
                    data-line={lineNumber}
                    className={
                      isTarget
                        ? 'bg-[#3b82f6]/15'
                        : 'hover:bg-[#161b22]/60'
                    }
                  >
                    <td className="select-none text-right pr-4 pl-4 py-0 text-[#484f58] tabular-nums w-12 align-top border-r border-[#1f242c]">
                      {lineNumber}
                    </td>
                    <td className="pl-4 pr-6 py-0 whitespace-pre text-[#e6edf3]">
                      {highlightLine(line, activeFile.language)}
                    </td>
                  </tr>
                );
              })}
            </tbody>
          </table>
        </div>
      </section>
    </div>
  );
};
