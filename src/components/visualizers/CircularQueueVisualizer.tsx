import { useMemo, useState } from 'react';
import type { ActiveTraceMeta } from '../../hooks/useCBackend';
import type { CircularQueueState } from '../../types/dsa';
import { computeCircularRingLayout } from '../../utils/treeLayout';
import {
  ControlButton,
  EmptyStage,
  MonoInput,
  OverflowUnderflowBanner,
  StageFrame,
} from './StageControls';

interface CircularQueueVisualizerProps {
  state: CircularQueueState;
  traceMeta: ActiveTraceMeta;
  isAnimating: boolean;
  onCommand: (action: string, params?: Record<string, string | number>) => void;
}

export function CircularQueueVisualizer({
  state,
  traceMeta,
  isAnimating,
  onCommand,
}: CircularQueueVisualizerProps) {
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

  const ringPositions = useMemo(
    () => computeCircularRingLayout(state.capacity, 190, 160, 102),
    [state.capacity]
  );

  return (
    <StageFrame
      controls={
        <>
          <MonoInput
            type="number"
            value={valueInput}
            onChange={setValueInput}
            placeholder="Value (int)"
            ariaLabel="Circular Queue value"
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
          structureName="Circular Queue"
        />

        {state.size === 0 ? (
          <EmptyStage detail="size = 0 · FRONT = -1 · REAR = -1 · 5-slot modulo ring empty" />
        ) : (
          <>
            <div className="text-xs font-mono text-[var(--text-muted)]">
              FRONT: {state.front} · REAR: {state.rear} · SIZE: {state.size} / {state.capacity}
            </div>

            <svg
              viewBox="0 0 380 320"
              className="w-full max-w-[380px] h-auto"
              role="img"
              aria-label="Circular Queue ring visualization"
            >
              <circle
                cx={190}
                cy={160}
                r={102}
                fill="none"
                stroke="var(--border-subtle)"
                strokeWidth={1.25}
                strokeDasharray="4 4"
              />
              {ringPositions.map((pos) => {
                const val = state.slots[pos.index];
                const occupied = val !== null;
                const isActive = traceMeta.activeIds.includes(pos.index);
                const isFront = pos.index === state.front;
                const isRear = pos.index === state.rear;
                const ptrTag =
                  isFront && isRear ? 'F/R' : isFront ? 'F' : isRear ? 'R' : `[${pos.index}]`;

                return (
                  <g key={pos.index} data-testid={`cq-slot-${pos.index}`}>
                    <circle
                      cx={pos.x}
                      cy={pos.y}
                      r={24}
                      fill={
                        isActive
                          ? '#eb5e28'
                          : occupied
                          ? 'var(--bg-surface)'
                          : 'var(--bg-canvas)'
                      }
                      stroke={
                        isActive
                          ? '#eb5e28'
                          : isRear
                          ? '#00afb9'
                          : isFront
                          ? '#eb5e28'
                          : occupied
                          ? 'var(--text-primary)'
                          : 'var(--border-subtle)'
                      }
                      strokeWidth={isFront || isRear ? 2.4 : 1.25}
                      strokeDasharray={occupied ? undefined : '3 3'}
                    />
                    <text
                      x={pos.x}
                      y={pos.y + 4}
                      textAnchor="middle"
                      fill={
                        isActive
                          ? '#252422'
                          : occupied
                          ? 'var(--text-primary)'
                          : 'var(--text-muted)'
                      }
                      className="font-mono text-xs font-semibold"
                    >
                      {occupied ? val : '—'}
                    </text>
                    {(isFront || isRear) && (
                      <rect
                        x={pos.labelX - (isFront && isRear ? 14 : 10)}
                        y={pos.labelY - 8}
                        width={isFront && isRear ? 28 : 20}
                        height={15}
                        fill={isFront ? '#eb5e28' : '#00afb9'}
                      />
                    )}
                    <text
                      x={pos.labelX}
                      y={pos.labelY + 3.5}
                      textAnchor="middle"
                      fill={isFront || isRear ? '#252422' : 'var(--text-muted)'}
                      className={`font-mono text-[10px] ${
                        isFront || isRear ? 'font-bold' : ''
                      }`}
                    >
                      {ptrTag}
                    </text>
                  </g>
                );
              })}
            </svg>

            {/* Linear Buffer Index Strip */}
            <div className="flex items-center justify-center flex-wrap">
              {state.slots.map((val, idx) => {
                const occupied = val !== null;
                const isActive = traceMeta.activeIds.includes(idx);
                const isFront = idx === state.front;
                const isRear = idx === state.rear;
                return (
                  <div
                    key={idx}
                    className={`w-12 h-12 border -ml-px first:ml-0 flex flex-col items-center justify-center font-mono text-xs ${
                      isActive
                        ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28] font-bold z-10'
                        : isRear
                        ? 'bg-[#00afb9] text-[#252422] border-[#00afb9] font-bold z-10'
                        : isFront
                        ? 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-2 border-[#eb5e28] z-10'
                        : occupied
                        ? 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-[var(--border-subtle)]'
                        : 'bg-[var(--bg-canvas)] text-[var(--text-muted)]/60 border-[var(--border-subtle)]'
                    }`}
                  >
                    <span>{occupied ? val : '—'}</span>
                    <span className="text-[9px] opacity-85">
                      {isFront && isRear ? 'F/R' : isFront ? 'F' : isRear ? 'R' : idx}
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
