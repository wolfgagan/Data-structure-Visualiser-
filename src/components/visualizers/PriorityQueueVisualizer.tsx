import { useState } from 'react';
import type { ActiveTraceMeta } from '../../hooks/useCBackend';
import type { PriorityQueueState } from '../../types/dsa';
import {
  ControlButton,
  EmptyStage,
  MonoInput,
  OverflowUnderflowBanner,
  StageFrame,
} from './StageControls';

interface PriorityQueueVisualizerProps {
  state: PriorityQueueState;
  traceMeta: ActiveTraceMeta;
  isAnimating: boolean;
  onCommand: (action: string, params?: Record<string, string | number>) => void;
}

export function PriorityQueueVisualizer({
  state,
  traceMeta,
  isAnimating,
  onCommand,
}: PriorityQueueVisualizerProps) {
  const [valInput, setValInput] = useState('');
  const [prioInput, setPrioInput] = useState('');

  const handleEnqueue = () => {
    const v = Number.parseInt(valInput, 10);
    const p = Number.parseInt(prioInput, 10);
    if (Number.isNaN(v) || Number.isNaN(p)) {
      onCommand('enqueue', {});
      return;
    }
    onCommand('enqueue', { value: v, priority: p });
    setValInput('');
    setPrioInput('');
  };

  return (
    <StageFrame
      controls={
        <>
          <MonoInput
            type="number"
            value={valInput}
            onChange={setValInput}
            placeholder="Value (int)"
            ariaLabel="Priority Queue value"
          />
          <MonoInput
            type="number"
            value={prioInput}
            onChange={setPrioInput}
            placeholder="Priority (1=high)"
            ariaLabel="Priority Queue priority"
            widthClass="w-40"
            onEnter={handleEnqueue}
          />
          <ControlButton
            label="Enqueue"
            variant="primary"
            disabled={isAnimating}
            onClick={handleEnqueue}
          />
          <ControlButton
            label="Dequeue Max-Prio"
            disabled={isAnimating}
            onClick={() => onCommand('dequeue')}
          />
          <ControlButton
            label="Peek Front"
            disabled={isAnimating}
            onClick={() => onCommand('peek')}
          />
          <div className="ml-auto">
            <ControlButton label="[ Clear ]" onClick={() => onCommand('clear')} />
          </div>
        </>
      }
    >
      <div className="flex flex-col items-center gap-6 w-full">
        <OverflowUnderflowBanner
          stackEvent={traceMeta.stackEvent}
          capacity={state.capacity}
          structureName="Priority Queue"
        />

        {state.size === 0 ? (
          <EmptyStage detail="size = 0 · Lower priority number = higher urgency (e.g. P=1 before P=5)" />
        ) : (
          <>
            <div className="text-xs font-mono text-[var(--text-muted)]">
              SIZE: {state.size} / {state.capacity} · Ordered Highest Urgency -&gt; Lowest
            </div>

            <div className="flex items-center justify-center flex-wrap gap-2.5">
              {state.items.map((item, idx) => {
                const isActive = traceMeta.activeIds.includes(idx);
                const isSecondary = traceMeta.secondaryIds.includes(idx);
                return (
                  <div key={`${idx}-${item.value}-${item.priority}`} className="flex flex-col items-center gap-1.5">
                    <div className="h-4 flex items-center text-[10px] font-mono font-bold">
                      {idx === 0 ? (
                        <span className="px-1.5 bg-[#eb5e28] text-[#252422]">NEXT OUT</span>
                      ) : isSecondary ? (
                        <span className="px-1.5 bg-[#00afb9] text-[#252422]">COMPARE</span>
                      ) : null}
                    </div>
                    <div
                      data-testid={`pq-cell-${idx}`}
                      className={`min-w-[82px] border font-mono transition-colors duration-150 ${
                        isActive
                          ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28] font-bold'
                          : isSecondary
                          ? 'bg-[#00afb9] text-[#252422] border-[#00afb9] font-bold'
                          : idx === 0
                          ? 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-2 border-[#eb5e28]'
                          : 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-[var(--border-subtle)]'
                      }`}
                    >
                      <div className="px-3 py-2.5 text-center border-b border-current/20">
                        <span className="text-base font-semibold">{item.value}</span>
                      </div>
                      <div className="px-3 py-1 text-center text-[11px] opacity-85">
                        P = {item.priority}
                      </div>
                    </div>
                    <span className="text-[11px] font-mono text-[var(--text-muted)]">
                      [{idx}]
                    </span>
                  </div>
                );
              })}
            </div>
          </>
        )}
      </div>
    </StageFrame>
  );
}
