import type { ReactNode } from 'react';

export function EmptyStage({ detail }: { detail?: string }) {
  return (
    <div
      data-testid="empty-stage"
      className="flex flex-col items-center justify-center text-center py-14 px-6 gap-2"
    >
      <p className="text-sm sm:text-base font-mono font-semibold tracking-tight text-[var(--text-primary)]">
        EMPTY — Perform an operation to add elements
      </p>
      {detail && <p className="text-xs font-mono text-[var(--text-muted)]">{detail}</p>}
    </div>
  );
}

export function OverflowUnderflowBanner({
  stackEvent,
  capacity,
  structureName,
}: {
  stackEvent?: 'OVERFLOW' | 'UNDERFLOW';
  capacity: number;
  structureName: string;
}) {
  if (!stackEvent) return null;
  const isOverflow = stackEvent === 'OVERFLOW';
  return (
    <div
      data-testid={isOverflow ? 'stack-overflow-banner' : 'stack-underflow-banner'}
      role="alert"
      className={`px-4 py-2 text-xs font-mono font-bold text-[#252422] border border-[#252422] dark:border-[#fffcf2] text-center ${
        isOverflow ? 'bg-[#eb5e28]' : 'bg-[#00afb9]'
      }`}
    >
      {isOverflow
        ? `STACK OVERFLOW — ${structureName} full (max size ${capacity})`
        : `STACK UNDERFLOW — ${structureName} empty (size == 0)`}
    </div>
  );
}

export function ControlButton({
  label,
  onClick,
  disabled = false,
  variant = 'default',
}: {
  label: string;
  onClick: () => void;
  disabled?: boolean;
  variant?: 'default' | 'primary';
}) {
  const base =
    'px-3.5 py-2 text-xs font-mono font-semibold border transition-colors duration-150 whitespace-nowrap shrink-0 cursor-pointer disabled:opacity-40 disabled:cursor-not-allowed focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-[#00afb9]';
  const style =
    variant === 'primary'
      ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28] hover:bg-[#00afb9] hover:text-[#252422] hover:border-[#00afb9]'
      : 'bg-[var(--bg-canvas)] text-[var(--text-primary)] border-[var(--border-subtle)] hover:bg-[#00afb9] hover:text-[#252422] hover:border-[#00afb9]';

  return (
    <button type="button" onClick={onClick} disabled={disabled} className={`${base} ${style}`}>
      {label}
    </button>
  );
}

export function MonoInput({
  value,
  onChange,
  placeholder,
  ariaLabel,
  type = 'text',
  widthClass = 'w-32',
  onEnter,
}: {
  value: string;
  onChange: (val: string) => void;
  placeholder: string;
  ariaLabel: string;
  type?: 'text' | 'number';
  widthClass?: string;
  onEnter?: () => void;
}) {
  return (
    <input
      type={type}
      value={value}
      aria-label={ariaLabel}
      placeholder={placeholder}
      onChange={(e) => onChange(e.target.value)}
      onKeyDown={(e) => {
        if (e.key === 'Enter' && onEnter) {
          e.preventDefault();
          onEnter();
        }
      }}
      className={`${widthClass} px-3 py-2 text-xs font-mono bg-[var(--bg-canvas)] text-[var(--text-primary)] placeholder:text-[var(--text-muted)]/75 border border-[var(--border-subtle)] focus:outline-none focus:border-[#00afb9]`}
    />
  );
}

export function StageFrame({
  controls,
  children,
}: {
  controls: ReactNode;
  children: ReactNode;
}) {
  return (
    <div className="flex flex-col gap-4 flex-1 min-h-0">
      <div className="p-4 border border-[var(--border-subtle)] bg-[var(--bg-surface)] flex flex-wrap items-center gap-2.5">
        {controls}
      </div>
      <div className="flex-1 min-h-[340px] border border-[var(--border-subtle)] bg-[var(--bg-canvas)] stage-dot-grid p-6 flex flex-col items-center justify-center overflow-x-auto">
        {children}
      </div>
    </div>
  );
}
