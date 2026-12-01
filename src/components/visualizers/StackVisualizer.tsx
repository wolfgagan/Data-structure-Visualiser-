import { useState } from 'react';
import type { ActiveTraceMeta } from '../../hooks/useCBackend';
import type { StackState } from '../../types/dsa';
import { ControlButton, MonoInput, StageFrame } from './StageControls';

interface StackVisualizerProps {
  state: StackState;
  traceMeta: ActiveTraceMeta;
  isAnimating: boolean;
  onCommand: (action: string, params?: Record<string, string | number>) => void;
}

export function StackVisualizer({
  state,
  traceMeta,
  isAnimating,
  onCommand,
}: StackVisualizerProps) {
  const [valueInput, setValueInput] = useState('');

  const handlePush = () => {
    const parsed = Number.parseInt(valueInput, 10);
    if (Number.isNaN(parsed)) {
      onCommand('push', {});
      return;
    }
    onCommand('push', { value: parsed });
    setValueInput('');
  };

  const isOverflow = traceMeta.stackEvent === 'OVERFLOW';
  const isUnderflow = traceMeta.stackEvent === 'UNDERFLOW';
  const slots = Array.from({ length: state.capacity }, (_, i) => i);

  return (
    <StageFrame
      controls={
        <>
          <MonoInput
            type="number"
            value={valueInput}
            onChange={setValueInput}
            placeholder="Value (int)"
            ariaLabel="Stack value"
            onEnter={handlePush}
          />
          <ControlButton
            label="Push"
            variant="primary"
            disabled={isAnimating}
            onClick={handlePush}
          />
          <ControlButton label="Pop" disabled={isAnimating} onClick={() => onCommand('pop')} />
          <ControlButton
            label="Peek Top"
            disabled={isAnimating}
            onClick={() => onCommand('peek')}
          />
          <div className="ml-auto">
            <ControlButton label="[ Clear ]" onClick={() => onCommand('clear')} />
          </div>
        </>
      }
    >
      <div className="flex flex-col items-center gap-5 w-full">
        {/* Boundary Status & Overflow / Underflow Callout */}
        <div className="flex flex-col items-center gap-2">
          <div className="text-xs font-mono text-[var(--text-muted)]">
            CAPACITY: {state.size} / {state.capacity} · TOP = {state.top}
          </div>

          {isOverflow && (
            <div
              data-testid="stack-overflow-banner"
              role="alert"
              className="px-4 py-2 text-xs font-mono font-bold bg-[#eb5e28] text-[#252422] border border-[#252422] dark:border-[#fffcf2]"
            >
              STACK OVERFLOW — Bucket full (top == {state.capacity - 1}, max size {state.capacity})
            </div>
          )}

          {isUnderflow && (
            <div
              data-testid="stack-underflow-banner"
              role="alert"
              className="px-4 py-2 text-xs font-mono font-bold bg-[#00afb9] text-[#252422] border border-[#252422] dark:border-[#fffcf2]"
            >
              STACK UNDERFLOW — Bucket empty (top == -1)
            </div>
          )}
        </div>

        {state.top < 0 && !isUnderflow && (
          <p
            data-testid="empty-stage"
            className="text-xs font-mono text-[var(--text-muted)]"
          >
            EMPTY — Perform an operation to add elements
          </p>
        )}

        {/* Fixed 5-Slot Open-Top Bucket */}
        <div className="flex flex-col-reverse items-center gap-2 min-w-[260px] px-5 pt-5 pb-4 border-x-2 border-b-2 border-[var(--text-primary)] transition-colors">
          {slots.map((idx) => {
            const occupied = idx <= state.top;
            const value = occupied ? state.items[idx] : null;
            const isActive = occupied && traceMeta.activeIds.includes(idx);
            const isTop = idx === state.top;

            return (
              <div key={idx} className="flex items-center gap-3 w-full">
                <span className="w-16 text-right text-[11px] font-mono font-semibold flex justify-end">
                  {isTop ? (
                    <span className="px-1.5 py-0.5 bg-[#eb5e28] text-[#252422] font-bold">
                      TOP -&gt;
                    </span>
                  ) : (
                    <span className="text-[var(--text-muted)]">[{idx}]</span>
                  )}
                </span>
                <div
                  data-testid={`stack-slot-${idx}`}
                  className={`flex-1 h-11 border flex items-center justify-center font-mono text-sm transition-colors duration-150 ${
                    isActive
                      ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28] font-bold'
                      : occupied
                      ? 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-[#00afb9]'
                      : 'border-dashed border-[var(--border-subtle)] text-[var(--text-muted)]/60'
                  }`}
                >
                  {occupied ? value : 'empty'}
                </div>
              </div>
            );
          })}
        </div>

        <div className="text-[11px] font-mono text-[var(--text-muted)]">
          {state.top < 0
            ? 'TOP = -1 (below floor [0])'
            : state.top === state.capacity - 1
            ? `TOP = ${state.top} (at ceiling — next Push triggers Stack Overflow)`
            : `TOP = ${state.top} (${state.capacity - state.size} slot(s) remaining)`}
        </div>
      </div>
    </StageFrame>
  );
}
