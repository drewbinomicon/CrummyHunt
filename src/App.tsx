import React, { useState } from 'react';
import { Download } from 'lucide-react';
import { PROJECT_FILES } from './data/projectFiles';
import { triggerZipDownload } from './utils/zipBuilder';
import { SourceExplorer } from './components/SourceExplorer';
import { BuildGuide } from './components/BuildGuide';
import { ArchitectureView } from './components/ArchitectureView';
import { ShellPreview } from './components/ShellPreview';

type ViewTab = 'source' | 'build' | 'architecture' | 'preview';

export default function App() {
  const [activeTab, setActiveTab] = useState<ViewTab>('source');
  const [selectedPath, setSelectedPath] = useState<string>('src/wpe_bridge.cpp');
  const [highlightToken, setHighlightToken] = useState<string | null>(null);

  const handleJumpToSource = (filePath: string, searchToken: string) => {
    setSelectedPath(filePath);
    setHighlightToken(searchToken);
    setActiveTab('source');
  };

  const navItems: Array<{ id: ViewTab; label: string }> = [
    { id: 'source', label: 'Source' },
    { id: 'build', label: 'Build' },
    { id: 'architecture', label: 'Architecture' },
    { id: 'preview', label: 'Preview' },
  ];

  return (
    <div className="h-screen w-screen overflow-hidden flex flex-col bg-[#0d1117] text-[#e6edf3]">
      {/* Strict 3-Zone Top Bar Contract */}
      <header className="h-14 px-4 sm:px-6 border-b border-[#262c36] bg-[#11161d] flex items-center justify-between gap-3 sm:gap-6 lg:gap-8 shrink-0">
        {/* Zone 1: Single-line Brand Wordmark */}
        <button
          type="button"
          onClick={() => setActiveTab('source')}
          className="text-sm sm:text-base font-bold tracking-tight text-[#f0f6fc] whitespace-nowrap shrink-0 hover:text-white transition-colors cursor-pointer"
        >
          CrummyHunt
        </button>

        {/* Zone 2: Clean single-line text navigation links */}
        <nav className="flex items-center h-full gap-3 sm:gap-5 md:gap-6" aria-label="Workspace sections">
          {navItems.map((item) => {
            const isActive = activeTab === item.id;
            return (
              <button
                key={item.id}
                type="button"
                onClick={() => setActiveTab(item.id)}
                className={`relative h-full inline-flex items-center px-1 text-xs sm:text-sm font-medium transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
                  isActive
                    ? 'text-[#f0f6fc]'
                    : 'text-[#8b949e] hover:text-[#e6edf3]'
                }`}
              >
                {item.label}
                {isActive && (
                  <span
                    aria-hidden="true"
                    className="absolute bottom-0 left-0 right-0 h-[2px] bg-[#3b82f6]"
                  />
                )}
              </button>
            );
          })}
        </nav>

        {/* Zone 3: Single Primary Action */}
        <div className="flex items-center shrink-0">
          <button
            type="button"
            onClick={() => triggerZipDownload(PROJECT_FILES)}
            className="inline-flex items-center gap-1.5 px-3 sm:px-4 py-2 rounded-md bg-[#3b82f6] hover:bg-[#2563eb] text-xs font-semibold text-white transition-colors whitespace-nowrap shrink-0 cursor-pointer"
          >
            <Download className="w-3.5 h-3.5" />
            <span className="hidden sm:inline">Download ZIP</span>
            <span className="sm:hidden">ZIP</span>
          </button>
        </div>
      </header>

      {/* Active Workspace View */}
      <main className="flex-1 flex flex-col min-h-0 overflow-hidden">
        {activeTab === 'source' && (
          <SourceExplorer
            selectedPath={selectedPath}
            onSelectPath={setSelectedPath}
            highlightToken={highlightToken}
            onClearHighlightToken={() => setHighlightToken(null)}
          />
        )}
        {activeTab === 'build' && (
          <BuildGuide onJumpToSource={handleJumpToSource} />
        )}
        {activeTab === 'architecture' && (
          <ArchitectureView onJumpToSource={handleJumpToSource} />
        )}
        {activeTab === 'preview' && <ShellPreview />}
      </main>
    </div>
  );
}
