import { useState } from 'react';
import type { ActiveTraceMeta } from '../../hooks/useCBackend';
import type { LinkedListState } from '../../types/dsa';
import { ControlButton, EmptyStage, MonoInput, StageFrame } from './StageControls';

interface LinkedListVisualizerProps {
  state: LinkedListState;
  traceMeta: ActiveTraceMeta;
  isAnimating: boolean;
  onCommand: (action: string, params?: Record<string, string | number>) => void;
}

export function LinkedListVisualizer({
  state,
  traceMeta,
  isAnimating,
  onCommand,
}: LinkedListVisualizerProps) {
  const [valInput, setValInput] = useState('');
  const [idxInput, setIdxInput] = useState('');

  const parseVal = (): number | null => {
    const n = Number.parseInt(valInput, 10);
    return Number.isNaN(n) ? null : n;
  };

  const handleActionWithVal = (action: 'insert_head' | 'insert_tail' | 'delete_value' | 'search') => {
    const v = parseVal();
    if (v === null) {
      onCommand(action, {});
      return;
    }
    onCommand(action, { value: v });
    setValInput('');
  };

  const handleInsertIndex = () => {
    const v = parseVal();
    const idx = Number.parseInt(idxInput, 10);
    if (v === null || Number.isNaN(idx)) {
      onCommand('insert_index', {});
      return;
    }
    onCommand('insert_index', { value: v, index: idx });
    setValInput('');
    setIdxInput('');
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
            ariaLabel="Linked List value"
          />
          <MonoInput
            type="number"
            value={idxInput}
            onChange={setIdxInput}
            placeholder="Index"
            ariaLabel="Linked List index"
            widthClass="w-20"
          />
          <ControlButton
            label="Insert Head"
            variant="primary"
            disabled={isAnimating}
            onClick={() => handleActionWithVal('insert_head')}
          />
          <ControlButton
            label="Insert Tail"
            disabled={isAnimating}
            onClick={() => handleActionWithVal('insert_tail')}
          />
          <ControlButton
            label="Insert Index"
            disabled={isAnimating}
            onClick={handleInsertIndex}
          />
          <ControlButton
            label="Delete Value"
            disabled={isAnimating}
            onClick={() => handleActionWithVal('delete_value')}
          />
          <ControlButton
            label="Search"
            disabled={isAnimating}
            onClick={() => handleActionWithVal('search')}
          />
          <div className="ml-auto">
            <ControlButton label="[ Clear ]" onClick={() => onCommand('clear')} />
          </div>
        </>
      }
    >
      {state.nodes.length === 0 ? (
        <EmptyStage detail="head = NULL · 0 heap allocations" />
      ) : (
        <div className="flex flex-col items-center gap-6 w-full">
          <div className="text-xs font-mono text-[var(--text-muted)]">
            HEAD: {state.headAddr} · SIZE: {state.size}
          </div>

          <div className="flex items-center justify-center flex-wrap gap-y-6 gap-x-2">
            <div className="px-2.5 py-1 border border-[#eb5e28] bg-[#eb5e28] text-xs font-mono font-bold text-[#252422]">
              HEAD -&gt;
            </div>

            {state.nodes.map((node, idx) => {
              const isActive = traceMeta.activeIds.includes(node.id);
              const isSecondary = traceMeta.secondaryIds.includes(node.id);
              return (
                <div key={node.id} className="flex items-center gap-2">
                  <div className="flex flex-col items-center gap-1">
                    <span className="text-[10px] font-mono text-[var(--text-muted)]">
                      [{idx}] {node.addr}
                    </span>
                    <div
                      data-testid={`ll-node-${idx}`}
                      className={`flex items-stretch border transition-colors duration-150 font-mono ${
                        isActive
                          ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28] font-bold'
                          : isSecondary
                          ? 'bg-[#00afb9] text-[#252422] border-[#00afb9] font-bold'
                          : 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-[var(--border-subtle)]'
                      }`}
                    >
                      <div className="px-3.5 py-3 border-r border-current/25 flex flex-col items-center min-w-[54px]">
                        <span className="text-[9px] opacity-65">DATA</span>
                        <span className="text-sm font-semibold">{node.value}</span>
                      </div>
                      <div className="px-2.5 py-3 flex flex-col items-center justify-center min-w-[98px]">
                        <span className="text-[9px] opacity-65">NEXT</span>
                        <span className="text-[10px]">{node.nextAddr}</span>
                      </div>
                    </div>
                  </div>
                  <svg viewBox="0 0 22 12" className="w-5 h-3 shrink-0" aria-hidden="true">
                    <line x1="0" y1="6" x2="18" y2="6" stroke="#00afb9" strokeWidth="1.8" />
                    <polyline points="13,2 19,6 13,10" fill="none" stroke="#00afb9" strokeWidth="1.8" />
                  </svg>
                </div>
              );
            })}

            <div className="px-2.5 py-2 border border-dashed border-[var(--border-subtle)] text-xs font-mono text-[var(--text-muted)]">
              NULL
            </div>
          </div>
        </div>
      )}
    </StageFrame>
  );
}
