import { useState } from 'react';
import type { ActiveTraceMeta } from '../../hooks/useCBackend';
import type { ArrayState } from '../../types/dsa';
import {
  ControlButton,
  EmptyStage,
  MonoInput,
  OverflowUnderflowBanner,
  StageFrame,
} from './StageControls';

interface ArrayVisualizerProps {
  state: ArrayState;
  traceMeta: ActiveTraceMeta;
  isAnimating: boolean;
  onCommand: (action: string, params?: Record<string, string | number>) => void;
}

export function ArrayVisualizer({
  state,
  traceMeta,
  isAnimating,
  onCommand,
}: ArrayVisualizerProps) {
  const [valInput, setValInput] = useState('');
  const [idxInput, setIdxInput] = useState('');

  const handleInsert = () => {
    const v = Number.parseInt(valInput, 10);
    const idx = idxInput.trim() === '' ? state.length : Number.parseInt(idxInput, 10);
    if (Number.isNaN(v) || Number.isNaN(idx)) {
      onCommand('insert_index', {});
      return;
    }
    onCommand('insert_index', { value: v, index: idx });
    setValInput('');
    setIdxInput('');
  };

  const handleDelete = () => {
    const idx = Number.parseInt(idxInput, 10);
    if (Number.isNaN(idx)) {
      onCommand('delete_index', {});
      return;
    }
    onCommand('delete_index', { index: idx });
    setIdxInput('');
  };

  const handleUpdate = () => {
    const v = Number.parseInt(valInput, 10);
    const idx = Number.parseInt(idxInput, 10);
    if (Number.isNaN(v) || Number.isNaN(idx)) {
      onCommand('update_index', {});
      return;
    }
    onCommand('update_index', { value: v, index: idx });
    setValInput('');
    setIdxInput('');
  };

  const handleSearch = (mode: 'linear_search' | 'binary_search') => {
    const v = Number.parseInt(valInput, 10);
    if (Number.isNaN(v)) {
      onCommand(mode, {});
      return;
    }
    onCommand(mode, { value: v });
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
            ariaLabel="Array value"
          />
          <MonoInput
            type="number"
            value={idxInput}
            onChange={setIdxInput}
            placeholder="Index"
            ariaLabel="Array index"
            widthClass="w-20"
          />
          <ControlButton
            label="Insert Index"
            variant="primary"
            disabled={isAnimating}
            onClick={handleInsert}
          />
          <ControlButton
            label="Delete Index"
            disabled={isAnimating}
            onClick={handleDelete}
          />
          <ControlButton
            label="Update Index"
            disabled={isAnimating}
            onClick={handleUpdate}
          />
          <ControlButton
            label="Linear Search"
            disabled={isAnimating}
            onClick={() => handleSearch('linear_search')}
          />
          <ControlButton
            label="Binary Search"
            disabled={isAnimating}
            onClick={() => handleSearch('binary_search')}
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
          structureName="Array"
        />

        {state.length === 0 ? (
          <EmptyStage detail="length = 0 · Contiguous buffer empty" />
        ) : (
          <>
            <div className="text-xs font-mono text-[var(--text-muted)]">
              LENGTH: {state.length} / {state.capacity}
              {traceMeta.pointers
                ? ` · LOW=${traceMeta.pointers.low} · MID=${traceMeta.pointers.mid} · HIGH=${traceMeta.pointers.high}`
                : ''}
            </div>

            <div className="flex items-center justify-center flex-wrap">
              {state.items.map((item, idx) => {
                const isActive = traceMeta.activeIds.includes(idx);
                const isSecondary = traceMeta.secondaryIds.includes(idx);
                const isMid = traceMeta.pointers?.mid === idx;
                const ptrLabels: string[] = [];
                if (traceMeta.pointers?.low === idx) ptrLabels.push('L');
                if (isMid) ptrLabels.push('M');
                if (traceMeta.pointers?.high === idx) ptrLabels.push('H');

                return (
                  <div key={`${idx}-${item}`} className="flex flex-col items-center gap-1.5 -ml-px first:ml-0">
                    <div className="h-4 flex items-center text-[10px] font-mono font-bold">
                      {ptrLabels.length > 0 && (
                        <span
                          className={`px-1.5 ${
                            isMid ? 'bg-[#eb5e28] text-[#252422]' : 'bg-[#00afb9] text-[#252422]'
                          }`}
                        >
                          {ptrLabels.join('/')}
                        </span>
                      )}
                    </div>
                    <div
                      data-testid={`array-cell-${idx}`}
                      className={`w-16 h-16 border flex items-center justify-center font-mono text-base transition-colors duration-150 ${
                        isActive
                          ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28] font-bold z-10'
                          : isSecondary
                          ? 'bg-[#00afb9] text-[#252422] border-[#00afb9] font-bold z-10'
                          : 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-[var(--border-subtle)]'
                      }`}
                    >
                      {item}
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
