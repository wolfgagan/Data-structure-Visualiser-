import { useState } from 'react';
import type { ActiveTraceMeta } from '../../hooks/useCBackend';
import type { DoublyLinkedListState } from '../../types/dsa';
import { ControlButton, EmptyStage, MonoInput, StageFrame } from './StageControls';

interface DoublyLinkedListVisualizerProps {
  state: DoublyLinkedListState;
  traceMeta: ActiveTraceMeta;
  isAnimating: boolean;
  onCommand: (action: string, params?: Record<string, string | number>) => void;
}

export function DoublyLinkedListVisualizer({
  state,
  traceMeta,
  isAnimating,
  onCommand,
}: DoublyLinkedListVisualizerProps) {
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
            ariaLabel="Doubly Linked List value"
          />
          <MonoInput
            type="number"
            value={idxInput}
            onChange={setIdxInput}
            placeholder="Index"
            ariaLabel="Doubly Linked List index"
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
          <ControlButton
            label="Reverse Traverse"
            disabled={isAnimating}
            onClick={() => onCommand('traverse_reverse')}
          />
          <div className="ml-auto">
            <ControlButton label="[ Clear ]" onClick={() => onCommand('clear')} />
          </div>
        </>
      }
    >
      {state.nodes.length === 0 ? (
        <EmptyStage detail="head = NULL · tail = NULL · 0 DListNode allocations" />
      ) : (
        <div className="flex flex-col items-center gap-6 w-full">
          <div className="text-xs font-mono text-[var(--text-muted)] text-center">
            HEAD: {state.headAddr} · TAIL: {state.tailAddr} · SIZE: {state.size}
          </div>

          <div className="flex items-center justify-center flex-wrap gap-y-6 gap-x-2">
            <div className="px-2.5 py-2 border border-dashed border-[var(--border-subtle)] text-xs font-mono text-[var(--text-muted)]">
              NULL &lt;-
            </div>

            {state.nodes.map((node, idx) => {
              const isActive = traceMeta.activeIds.includes(node.id);
              const isSecondary = traceMeta.secondaryIds.includes(node.id);
              const isHead = idx === 0;
              const isTail = idx === state.nodes.length - 1;
              return (
                <div key={node.id} className="flex items-center gap-2">
                  <div className="flex flex-col items-center gap-1">
                    <span className="text-[10px] font-mono text-[var(--text-muted)] flex items-center gap-1.5">
                      {isHead && isTail ? (
                        <span className="px-1 bg-[#eb5e28] text-[#252422] font-bold">HEAD/TAIL</span>
                      ) : (
                        <>
                          {isHead && (
                            <span className="px-1 bg-[#eb5e28] text-[#252422] font-bold">HEAD</span>
                          )}
                          {isTail && (
                            <span className="px-1 bg-[#00afb9] text-[#252422] font-bold">TAIL</span>
                          )}
                        </>
                      )}
                      <span>[{idx}] {node.addr}</span>
                    </span>
                    <div
                      data-testid={`dll-node-${idx}`}
                      className={`flex items-stretch border transition-colors duration-150 font-mono ${
                        isActive
                          ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28] font-bold'
                          : isSecondary
                          ? 'bg-[#00afb9] text-[#252422] border-[#00afb9] font-bold'
                          : 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-[var(--border-subtle)]'
                      }`}
                    >
                      <div className="px-2 py-2.5 border-r border-current/25 flex flex-col items-center justify-center min-w-[82px]">
                        <span className="text-[9px] opacity-65">PREV</span>
                        <span className="text-[10px]">{node.prevAddr}</span>
                      </div>
                      <div className="px-3.5 py-2.5 border-r border-current/25 flex flex-col items-center justify-center min-w-[50px]">
                        <span className="text-[9px] opacity-65">DATA</span>
                        <span className="text-sm font-semibold">{node.value}</span>
                      </div>
                      <div className="px-2 py-2.5 flex flex-col items-center justify-center min-w-[82px]">
                        <span className="text-[9px] opacity-65">NEXT</span>
                        <span className="text-[10px]">{node.nextAddr}</span>
                      </div>
                    </div>
                  </div>
                  {idx < state.nodes.length - 1 && (
                    <svg viewBox="0 0 24 16" className="w-6 h-4 shrink-0" aria-hidden="true">
                      <line x1="2" y1="5" x2="20" y2="5" stroke="#eb5e28" strokeWidth="1.6" />
                      <polyline points="16,2 21,5 16,8" fill="none" stroke="#eb5e28" strokeWidth="1.6" />
                      <line x1="22" y1="11" x2="4" y2="11" stroke="#00afb9" strokeWidth="1.6" />
                      <polyline points="8,8 3,11 8,14" fill="none" stroke="#00afb9" strokeWidth="1.6" />
                    </svg>
                  )}
                </div>
              );
            })}

            <div className="px-2.5 py-2 border border-dashed border-[var(--border-subtle)] text-xs font-mono text-[var(--text-muted)]">
              -&gt; NULL
            </div>
          </div>
        </div>
      )}
    </StageFrame>
  );
}
