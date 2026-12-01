import type { ReactNode } from 'react';
import type { ActiveTraceMeta } from '../hooks/useCBackend';
import type { ModuleDefinition } from '../utils/dsaMetadata';

interface WorkspaceShellProps {
  moduleDef: ModuleDefinition;
  isDark: boolean;
  speed: number;
  onSpeedChange: (val: number) => void;
  onToggleTheme: () => void;
  onBack: () => void;
  memorySummary: string;
  traceMeta: ActiveTraceMeta;
  children: ReactNode;
}

export function WorkspaceShell({
  moduleDef,
  isDark,
  speed,
  onSpeedChange,
  onToggleTheme,
  onBack,
  memorySummary,
  traceMeta,
  children,
}: WorkspaceShellProps) {
  const statusLabel =
    traceMeta.stackEvent === 'OVERFLOW'
      ? 'OVERFLOW'
      : traceMeta.stackEvent === 'UNDERFLOW'
      ? 'UNDERFLOW'
      : traceMeta.status === 'error'
      ? 'ERROR'
      : traceMeta.status === 'found'
      ? 'FOUND'
      : traceMeta.status === 'not_found'
      ? 'NOT FOUND'
      : traceMeta.status === 'done'
      ? 'DONE'
      : traceMeta.status === 'step'
      ? 'TRACE'
      : 'READY';

  const isFaultStatus =
    traceMeta.status === 'error' || Boolean(traceMeta.stackEvent);
  const isTraceStatus =
    !isFaultStatus &&
    (traceMeta.status === 'step' || traceMeta.status === 'found');

  return (
    <div className="min-h-screen flex flex-col bg-[var(--bg-canvas)] text-[var(--text-primary)] transition-colors duration-150">
      {/* Top Bar */}
      <header className="border-b border-[var(--border-subtle)] bg-[var(--bg-canvas)]">
        <div className="max-w-[1440px] mx-auto px-4 sm:px-6 py-3.5 flex flex-wrap items-center justify-between gap-4">
          <div className="flex items-center gap-4 min-w-0">
            <button
              type="button"
              onClick={onBack}
              className="px-3 py-1.5 text-xs font-mono font-semibold border border-[var(--border-subtle)] bg-[var(--bg-surface)] text-[var(--text-primary)] hover:bg-[#00afb9] hover:text-[#252422] hover:border-[#00afb9] transition-colors whitespace-nowrap shrink-0 cursor-pointer"
            >
              [ &lt;- Back ]
            </button>
            <div className="flex items-baseline gap-3 min-w-0">
              <h1 className="text-lg sm:text-xl font-bold tracking-tight truncate">
                {moduleDef.title}
              </h1>
              <span className="hidden sm:inline text-xs font-mono text-[var(--text-muted)]">
                {moduleDef.subtitle}
              </span>
            </div>
          </div>

          <div className="flex items-center gap-5 flex-wrap">
            <label className="flex items-center gap-3 text-xs font-mono text-[var(--text-muted)]">
              <span className="whitespace-nowrap">Speed: {speed.toFixed(1)}x</span>
              <input
                type="range"
                min={0.5}
                max={2.0}
                step={0.1}
                value={speed}
                aria-label="Animation Speed Slider"
                onChange={(e) => onSpeedChange(parseFloat(e.target.value))}
                className="mono-slider w-24 sm:w-32"
              />
            </label>

            <button
              type="button"
              onClick={onToggleTheme}
              aria-label={isDark ? 'Invert Theme to Light Palette' : 'Invert Theme to Dark Palette'}
              className="px-3.5 py-1.5 text-xs font-mono font-semibold border border-[#00afb9] bg-[var(--bg-surface)] text-[var(--text-primary)] hover:bg-[#00afb9] hover:text-[#252422] transition-colors whitespace-nowrap shrink-0 cursor-pointer"
            >
              [ INVERT THEME ]
            </button>
          </div>
        </div>
      </header>

      {/* Main Split: Left Overview Sidebar + Center Stage & Logic Code */}
      <div className="flex-1 max-w-[1440px] w-full mx-auto grid grid-cols-1 lg:grid-cols-[330px_1fr]">
        {/* Left Sidebar: Detailed Overview */}
        <aside className="border-b lg:border-b-0 lg:border-r border-[var(--border-subtle)] bg-[var(--bg-surface)] p-5 space-y-6">
          <div className="space-y-2">
            <div className="text-xs font-mono font-semibold text-[#eb5e28]">
              {moduleDef.group}
            </div>
            <h2 className="text-base font-semibold tracking-tight text-[var(--text-primary)]">
              How It Works
            </h2>
            <p className="text-sm text-[var(--text-muted)] leading-relaxed">
              {moduleDef.howItWorks}
            </p>
          </div>

          <div className="space-y-2 border-t border-[var(--border-subtle)] pt-4">
            <h3 className="text-xs font-mono uppercase tracking-wider text-[var(--text-primary)] font-semibold">
              Where It Is Used
            </h3>
            <ul className="space-y-1.5 text-sm text-[var(--text-muted)] list-disc pl-4 marker:text-[#eb5e28]">
              {moduleDef.whereUsed.map((item) => (
                <li key={item} className="leading-snug">
                  {item}
                </li>
              ))}
            </ul>
          </div>

          <div className="space-y-2 border-t border-[var(--border-subtle)] pt-4">
            <h3 className="text-xs font-mono uppercase tracking-wider text-[var(--text-primary)] font-semibold">
              Advantages
            </h3>
            <ul className="space-y-1.5 text-sm text-[var(--text-muted)] list-disc pl-4 marker:text-[#00afb9]">
              {moduleDef.advantages.map((item) => (
                <li key={item} className="leading-snug">
                  {item}
                </li>
              ))}
            </ul>
          </div>

          <div className="space-y-2 border-t border-[var(--border-subtle)] pt-4">
            <h3 className="text-xs font-mono uppercase tracking-wider text-[var(--text-muted)]">
              Live C Memory State
            </h3>
            <div className="p-3 border border-[var(--border-subtle)] border-l-2 border-l-[#00afb9] bg-[var(--bg-canvas)] space-y-1.5">
              <div
                data-testid="memory-summary"
                className="text-xs font-mono font-semibold text-[var(--text-primary)]"
              >
                {memorySummary}
              </div>
              <p className="text-xs text-[var(--text-muted)]">{moduleDef.cMemoryNote}</p>
            </div>
          </div>
        </aside>

        {/* Center Stage + C Logic Code + Bottom Live Narration Bar */}
        <main className="flex flex-col min-w-0">
          <div className="flex-1 p-5 sm:p-6 flex flex-col gap-5 min-w-0">
            {children}

            {/* Small Core C Logic Code Reference Below Each Data Structure */}
            <section
              aria-label="Core C logic implementation"
              className="border border-[var(--border-subtle)] bg-[var(--bg-surface)]"
            >
              <div className="px-4 py-2.5 border-b border-[var(--border-subtle)] flex items-center justify-between">
                <h3 className="text-xs font-mono font-semibold uppercase tracking-wider text-[var(--text-primary)]">
                  C Logic Reference — {moduleDef.title}
                </h3>
                <span className="px-2 py-0.5 text-[11px] font-mono font-bold bg-[#00afb9] text-[#252422]">
                  C11
                </span>
              </div>
              <pre className="p-4 text-xs font-mono leading-relaxed overflow-x-auto text-[var(--text-primary)] bg-[var(--bg-canvas)]">
                <code>{moduleDef.cLogicCode}</code>
              </pre>
            </section>
          </div>

          {/* Bottom Live Narration Bar */}
          <div
            data-testid="narration-bar"
            className="border-t border-[var(--border-subtle)] bg-[var(--bg-surface)] px-5 sm:px-6 py-3.5 flex flex-wrap items-center justify-between gap-4"
          >
            <div className="flex items-center gap-3 min-w-0 flex-1">
              <span
                className={`px-2 py-0.5 text-[11px] font-mono font-bold border whitespace-nowrap shrink-0 ${
                  isFaultStatus
                    ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28]'
                    : isTraceStatus
                    ? 'bg-[#00afb9] text-[#252422] border-[#00afb9]'
                    : 'border-[#00afb9] text-[var(--text-primary)] bg-[var(--bg-canvas)]'
                }`}
              >
                {statusLabel}
              </span>
              <p className="text-sm font-mono text-[var(--text-primary)] truncate">
                {traceMeta.narration}
              </p>
            </div>
            {traceMeta.totalSteps > 0 && (
              <span className="text-xs font-mono text-[var(--text-muted)] whitespace-nowrap shrink-0">
                Step {traceMeta.stepIndex} / {traceMeta.totalSteps}
              </span>
            )}
          </div>
        </main>
      </div>
    </div>
  );
}
