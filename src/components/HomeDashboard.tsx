import type { ModuleId } from '../types/dsa';
import { MODULES, type ModuleGroup } from '../utils/dsaMetadata';

interface HomeDashboardProps {
  isDark: boolean;
  onToggleTheme: () => void;
  onSelectModule: (id: ModuleId) => void;
}

const GROUP_ORDER: ModuleGroup[] = [
  'Linear & Queues',
  'Linked Memory',
  'Trees, Graphs & Parsing',
];

function ModuleSchematic({ id }: { id: ModuleId }) {
  switch (id) {
    case 'queue':
      return (
        <svg viewBox="0 0 180 44" className="w-full h-11" aria-hidden="true">
          <rect x="20" y="11" width="30" height="22" fill="#eb5e28" stroke="#eb5e28" strokeWidth="1.2" />
          <rect x="54" y="11" width="30" height="22" fill="none" stroke="currentColor" strokeWidth="1.2" />
          <rect x="88" y="11" width="30" height="22" fill="none" stroke="currentColor" strokeWidth="1.2" />
          <rect x="122" y="11" width="30" height="22" fill="#00afb9" stroke="#00afb9" strokeWidth="1.2" />
          <path d="M6 22 H18" stroke="#eb5e28" strokeWidth="1.4" />
          <path d="M154 22 H172" stroke="#00afb9" strokeWidth="1.4" />
        </svg>
      );
    case 'circular_queue':
      return (
        <svg viewBox="0 0 180 44" className="w-full h-11" aria-hidden="true">
          <circle cx="90" cy="22" r="15" fill="none" stroke="currentColor" strokeWidth="1.1" strokeDasharray="3 2" opacity="0.55" />
          <circle cx="90" cy="7" r="3.8" fill="#eb5e28" />
          <circle cx="104" cy="17" r="3.2" fill="none" stroke="currentColor" strokeWidth="1.2" />
          <circle cx="99" cy="34" r="3.2" fill="none" stroke="currentColor" strokeWidth="1.2" />
          <circle cx="81" cy="34" r="3.2" fill="none" stroke="currentColor" strokeWidth="1.2" />
          <circle cx="76" cy="17" r="3.8" fill="#00afb9" />
        </svg>
      );
    case 'priority_queue':
      return (
        <svg viewBox="0 0 180 44" className="w-full h-11" aria-hidden="true">
          <rect x="18" y="10" width="42" height="24" fill="#eb5e28" />
          <rect x="68" y="10" width="42" height="24" fill="none" stroke="#00afb9" strokeWidth="1.5" />
          <rect x="118" y="10" width="42" height="24" fill="none" stroke="currentColor" strokeWidth="1.2" />
        </svg>
      );
    case 'stack':
      return (
        <svg viewBox="0 0 180 44" className="w-full h-11" aria-hidden="true">
          <path d="M64 5 V39 H116 V5" fill="none" stroke="currentColor" strokeWidth="1.35" />
          <rect x="70" y="29" width="40" height="6" fill="#00afb9" />
          <rect x="70" y="20" width="40" height="6" fill="none" stroke="currentColor" strokeWidth="1.1" />
          <rect x="70" y="11" width="40" height="6" fill="#eb5e28" />
        </svg>
      );
    case 'linked_list':
      return (
        <svg viewBox="0 0 180 44" className="w-full h-11" aria-hidden="true">
          <rect x="12" y="12" width="38" height="20" fill="none" stroke="#eb5e28" strokeWidth="1.3" />
          <line x1="36" y1="12" x2="36" y2="32" stroke="#eb5e28" strokeWidth="1" />
          <path d="M50 22 H68" stroke="#00afb9" strokeWidth="1.5" />
          <rect x="70" y="12" width="38" height="20" fill="none" stroke="#00afb9" strokeWidth="1.3" />
          <line x1="94" y1="12" x2="94" y2="32" stroke="#00afb9" strokeWidth="1" />
          <path d="M108 22 H126" stroke="currentColor" strokeWidth="1.2" />
          <text x="132" y="26" fill="currentColor" fontSize="10" fontFamily="monospace">NULL</text>
        </svg>
      );
    case 'doubly_linked_list':
      return (
        <svg viewBox="0 0 180 44" className="w-full h-11" aria-hidden="true">
          <rect x="26" y="12" width="46" height="20" fill="none" stroke="currentColor" strokeWidth="1.2" />
          <line x1="40" y1="12" x2="40" y2="32" stroke="currentColor" strokeWidth="1" />
          <line x1="58" y1="12" x2="58" y2="32" stroke="currentColor" strokeWidth="1" />
          <path d="M72 19 H108" stroke="#eb5e28" strokeWidth="1.4" />
          <path d="M108 25 H72" stroke="#00afb9" strokeWidth="1.4" />
          <rect x="108" y="12" width="46" height="20" fill="none" stroke="currentColor" strokeWidth="1.2" />
          <line x1="122" y1="12" x2="122" y2="32" stroke="currentColor" strokeWidth="1" />
          <line x1="140" y1="12" x2="140" y2="32" stroke="currentColor" strokeWidth="1" />
        </svg>
      );
    case 'array':
      return (
        <svg viewBox="0 0 180 44" className="w-full h-11" aria-hidden="true">
          <rect x="20" y="11" width="140" height="22" fill="none" stroke="currentColor" strokeWidth="1.2" />
          <rect x="48" y="11" width="28" height="22" fill="#00afb9" />
          <rect x="76" y="11" width="28" height="22" fill="#eb5e28" />
          <line x1="48" y1="11" x2="48" y2="33" stroke="currentColor" strokeWidth="1" />
          <line x1="76" y1="11" x2="76" y2="33" stroke="currentColor" strokeWidth="1" />
          <line x1="104" y1="11" x2="104" y2="33" stroke="currentColor" strokeWidth="1" />
          <line x1="132" y1="11" x2="132" y2="33" stroke="currentColor" strokeWidth="1" />
        </svg>
      );
    case 'graph':
      return (
        <svg viewBox="0 0 180 44" className="w-full h-11" aria-hidden="true">
          <line x1="56" y1="13" x2="124" y2="13" stroke="#00afb9" strokeWidth="1.4" />
          <line x1="56" y1="13" x2="90" y2="33" stroke="#eb5e28" strokeWidth="1.5" />
          <line x1="124" y1="13" x2="90" y2="33" stroke="currentColor" strokeWidth="1.2" />
          <circle cx="56" cy="13" r="4.5" fill="#00afb9" />
          <circle cx="124" cy="13" r="4.5" fill="none" stroke="#00afb9" strokeWidth="1.4" />
          <circle cx="90" cy="33" r="5" fill="#eb5e28" />
        </svg>
      );
    case 'bst':
      return (
        <svg viewBox="0 0 180 44" className="w-full h-11" aria-hidden="true">
          <line x1="90" y1="10" x2="58" y2="26" stroke="#eb5e28" strokeWidth="1.4" />
          <line x1="90" y1="10" x2="122" y2="26" stroke="#00afb9" strokeWidth="1.4" />
          <line x1="58" y1="26" x2="42" y2="38" stroke="#eb5e28" strokeWidth="1.4" />
          <circle cx="90" cy="10" r="4.5" fill="#00afb9" />
          <circle cx="58" cy="26" r="4.5" fill="none" stroke="#00afb9" strokeWidth="1.4" />
          <circle cx="122" cy="26" r="4.5" fill="none" stroke="currentColor" strokeWidth="1.2" />
          <circle cx="42" cy="38" r="4.5" fill="#eb5e28" />
        </svg>
      );
    case 'infix':
      return (
        <svg viewBox="0 0 180 44" className="w-full h-11" aria-hidden="true">
          <text x="20" y="25" fill="currentColor" fontSize="11" fontFamily="monospace">(A+B)*C</text>
          <path d="M84 22 H102" stroke="#00afb9" strokeWidth="1.6" />
          <text x="110" y="25" fill="#eb5e28" fontSize="11" fontFamily="monospace" fontWeight="700">AB+C*</text>
        </svg>
      );
  }
}

export function HomeDashboard({
  isDark,
  onToggleTheme,
  onSelectModule,
}: HomeDashboardProps) {
  return (
    <div className="min-h-screen bg-[var(--bg-canvas)] text-[var(--text-primary)] transition-colors duration-150">
      <header className="border-b border-[var(--border-subtle)] sticky top-0 z-20 bg-[var(--bg-canvas)]/95 backdrop-blur-xs">
        <div className="max-w-7xl mx-auto px-6 py-4 flex items-center justify-between gap-8">
          <a
            href="#/"
            onClick={(e) => e.preventDefault()}
            className="text-base sm:text-lg font-bold tracking-tight whitespace-nowrap shrink-0 font-mono flex items-center gap-2"
          >
            <span className="inline-block w-2.5 h-2.5 bg-[#00afb9]" aria-hidden="true" />
            <span>DSA VISUALIZER</span>
          </a>

          <nav
            aria-label="Structure groups"
            className="hidden md:flex items-center gap-6 text-sm text-[var(--text-muted)]"
          >
            <a
              href="#group-0"
              className="hover:text-[var(--text-primary)] dark:hover:text-[#00afb9] border-b-2 border-transparent hover:border-[#00afb9] py-0.5 transition-colors whitespace-nowrap shrink-0"
            >
              Linear &amp; Queues
            </a>
            <a
              href="#group-1"
              className="hover:text-[var(--text-primary)] dark:hover:text-[#00afb9] border-b-2 border-transparent hover:border-[#00afb9] py-0.5 transition-colors whitespace-nowrap shrink-0"
            >
              Linked Memory
            </a>
            <a
              href="#group-2"
              className="hover:text-[var(--text-primary)] dark:hover:text-[#00afb9] border-b-2 border-transparent hover:border-[#00afb9] py-0.5 transition-colors whitespace-nowrap shrink-0"
            >
              Trees &amp; Graphs
            </a>
          </nav>

          <div className="shrink-0">
            <button
              type="button"
              onClick={onToggleTheme}
              aria-label={isDark ? 'Invert Theme to Light Palette' : 'Invert Theme to Dark Palette'}
              className="px-4 py-2 text-xs font-mono font-semibold border border-[#00afb9] bg-[var(--bg-surface)] text-[var(--text-primary)] hover:bg-[#00afb9] hover:text-[#252422] transition-colors duration-150 whitespace-nowrap shrink-0 cursor-pointer"
            >
              [ INVERT THEME ]
            </button>
          </div>
        </div>
      </header>

      <main className="max-w-7xl mx-auto px-6 py-10 space-y-12">
        <section className="grid grid-cols-1 lg:grid-cols-[1fr_280px] gap-8 items-end border-b border-[var(--border-subtle)] pb-8">
          <div className="space-y-3">
            <p className="text-xs font-mono font-semibold text-[#eb5e28] flex items-center gap-2">
              <span>Algorithm Laboratory</span>
              <span className="text-[#00afb9]">·</span>
              <span className="px-1.5 py-0.5 bg-[#00afb9] text-[#252422] font-bold">Pure C11 Engine</span>
            </p>
            <h1 className="text-3xl sm:text-4xl lg:text-5xl font-bold tracking-tight text-balance">
              Data Structures &amp; Memory Traces
            </h1>
            <p className="text-sm sm:text-base text-[var(--text-muted)] leading-relaxed max-w-2xl">
              Every data structure opens completely empty. Perform operations directly against
              compiled C memory and inspect pointer updates, boundary conditions, and source logic
              frame by frame.
            </p>
          </div>

          <div className="border border-[var(--border-subtle)] border-l-2 border-l-[#00afb9] bg-[var(--bg-surface)] p-4 font-mono text-xs space-y-1.5">
            <div className="flex justify-between text-[var(--text-muted)]">
              <span>Available Modules</span>
              <span className="text-[var(--text-primary)] font-semibold">10</span>
            </div>
            <div className="flex justify-between text-[var(--text-muted)]">
              <span>Initial State</span>
              <span className="text-[var(--text-primary)] dark:text-[#00afb9] font-semibold">Empty</span>
            </div>
            <div className="flex justify-between text-[var(--text-muted)]">
              <span>Execution Core</span>
              <span className="text-[#eb5e28] font-semibold">Pure C11</span>
            </div>
          </div>
        </section>

        <div className="space-y-12">
          {GROUP_ORDER.map((groupName, gIdx) => {
            const items = MODULES.filter((m) => m.group === groupName);
            return (
              <section key={groupName} id={`group-${gIdx}`} className="space-y-5">
                <div className="flex items-baseline justify-between border-b border-[var(--border-subtle)] pb-2.5">
                  <h2 className="text-lg font-semibold tracking-tight">
                    <span className="text-[#eb5e28] font-mono mr-2">
                      {String(gIdx + 1).padStart(2, '0')}.
                    </span>
                    {groupName}
                  </h2>
                  <span className="text-xs font-mono px-2 py-0.5 border border-[#00afb9] text-[var(--text-primary)] dark:text-[#00afb9]">
                    {items.length} {items.length === 1 ? 'Module' : 'Modules'}
                  </span>
                </div>

                <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 gap-4">
                  {items.map((mod) => (
                    <button
                      key={mod.id}
                      type="button"
                      onClick={() => onSelectModule(mod.id)}
                      className="group text-left border border-[var(--border-subtle)] bg-[var(--bg-surface)] hover:border-[#eb5e28] transition-colors duration-150 flex flex-col justify-between cursor-pointer focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-[#00afb9]"
                    >
                      <div className="p-5 space-y-4 w-full">
                        <div className="flex items-center justify-between gap-2 text-xs font-mono text-[var(--text-muted)]">
                          <span>{mod.subtitle}</span>
                        </div>

                        <div className="py-3 px-2 bg-[var(--bg-canvas)] border border-[var(--border-subtle)] text-[var(--text-primary)] group-hover:border-[#00afb9] transition-colors">
                          <ModuleSchematic id={mod.id} />
                        </div>

                        <div className="space-y-1.5">
                          <h3 className="text-lg font-semibold tracking-tight text-[var(--text-primary)]">
                            {mod.title}
                          </h3>
                          <p className="text-sm text-[var(--text-muted)] leading-snug">
                            {mod.cardSummary}
                          </p>
                        </div>
                      </div>

                      <div className="px-5 py-3 border-t border-[var(--border-subtle)] flex items-center justify-between w-full text-xs font-mono font-semibold text-[var(--text-primary)] group-hover:bg-[#eb5e28] group-hover:text-[#252422] group-hover:border-[#eb5e28] transition-colors">
                        <span>Open Visualizer</span>
                        <span aria-hidden="true">-&gt;</span>
                      </div>
                    </button>
                  ))}
                </div>
              </section>
            );
          })}
        </div>
      </main>
    </div>
  );
}
