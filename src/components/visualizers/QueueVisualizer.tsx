import { useState } from 'react';
import type { ActiveTraceMeta } from '../../hooks/useCBackend';
import type { QueueState } from '../../types/dsa';
import {
  ControlButton,
  EmptyStage,
  MonoInput,
  OverflowUnderflowBanner,
  StageFrame,
} from './StageControls';

interface QueueVisualizerProps {
  state: QueueState;
  traceMeta: ActiveTraceMeta;
  isAnimating: boolean;
  onCommand: (action: string, params?: Record<string, string | number>) => void;
}

export function QueueVisualizer({
  state,
  traceMeta,
  isAnimating,
  onCommand,
}: QueueVisualizerProps) {
  const [valueInput, setValueInput] = useState('');

  const handleEnqueue = () => {
    const parsed = Number.parseInt(valueInput, 10);
    if (Number.isNaN(parsed)) {
      onCommand('enqueue', {});
      return;
    }
    onCommand('enqueue', { value: parsed });
    setValueInput('');
  };

  return (
    <StageFrame
      controls={
        <>
          <MonoInput
            type="number"
            value={valueInput}
            onChange={setValueInput}
            placeholder="Value (int)"
            ariaLabel="Queue value"
            onEnter={handleEnqueue}
          />
          <ControlButton
            label="Enqueue"
            variant="primary"
            disabled={isAnimating}
            onClick={handleEnqueue}
          />
          <ControlButton
            label="Dequeue"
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
          structureName="Queue"
        />

        {state.size === 0 ? (
          <EmptyStage detail="size = 0 · FRONT = NULL · REAR = NULL" />
        ) : (
          <>
            <div className="flex items-center gap-4 text-xs font-mono text-[var(--text-muted)]">
              <span>FRONT: index {state.front}</span>
              <span>·</span>
              <span>REAR: index {state.rear}</span>
              <span>·</span>
              <span>SIZE: {state.size} / {state.capacity}</span>
            </div>

            <div className="flex items-center justify-center flex-wrap gap-2">
              <span className="text-xs font-mono font-semibold px-1.5 py-0.5 border border-[#eb5e28] text-[var(--text-primary)] mr-1">
                OUT &lt;-
              </span>
              {state.items.map((item, idx) => {
                const isActive = traceMeta.activeIds.includes(idx);
                const isFront = idx === state.front;
                const isRear = idx === state.rear;
                return (
                  <div key={`${idx}-${item}`} className="flex flex-col items-center gap-1.5">
                    <div className="h-4 flex items-center text-[10px] font-mono font-bold">
                      {isFront && isRear ? (
                        <span className="px-1.5 bg-[#eb5e28] text-[#252422]">FRONT / REAR</span>
                      ) : isFront ? (
                        <span className="px-1.5 bg-[#eb5e28] text-[#252422]">FRONT</span>
                      ) : isRear ? (
                        <span className="px-1.5 bg-[#00afb9] text-[#252422]">REAR</span>
                      ) : null}
                    </div>
                    <div
                      data-testid={`queue-cell-${idx}`}
                      className={`w-16 h-16 border flex flex-col items-center justify-center font-mono transition-colors duration-150 ${
                        isActive
                          ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28] font-bold'
                          : isRear
                          ? 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-2 border-[#00afb9]'
                          : 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-[var(--border-strong)]/45'
                      }`}
                    >
                      <span className="text-base font-semibold">{item}</span>
                    </div>
                    <span className="text-[11px] font-mono text-[var(--text-muted)]">
                      [{idx}]
                    </span>
                  </div>
                );
              })}
              <span className="text-xs font-mono font-semibold px-1.5 py-0.5 border border-[#00afb9] text-[var(--text-primary)] ml-1">
                &lt;- IN
              </span>
            </div>
          </>
        )}
      </div>
    </StageFrame>
  );
}
