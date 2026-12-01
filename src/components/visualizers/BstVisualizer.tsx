import { useMemo, useState } from 'react';
import type { ActiveTraceMeta } from '../../hooks/useCBackend';
import type { BstState } from '../../types/dsa';
import { computeBstLayout } from '../../utils/treeLayout';
import { ControlButton, EmptyStage, MonoInput, StageFrame } from './StageControls';

interface BstVisualizerProps {
  state: BstState;
  traceMeta: ActiveTraceMeta;
  isAnimating: boolean;
  onCommand: (action: string, params?: Record<string, string | number>) => void;
}

export function BstVisualizer({
  state,
  traceMeta,
  isAnimating,
  onCommand,
}: BstVisualizerProps) {
  const [valInput, setValInput] = useState('');

  const handleWithVal = (action: 'insert' | 'delete' | 'search') => {
    const v = Number.parseInt(valInput, 10);
    if (Number.isNaN(v)) {
      onCommand(action, {});
      return;
    }
    onCommand(action, { value: v });
    if (action !== 'search') setValInput('');
  };

  const layout = useMemo(
    () => computeBstLayout(state.rootId, state.nodes, 740, 74),
    [state.rootId, state.nodes]
  );

  return (
    <StageFrame
      controls={
        <>
          <MonoInput
            type="number"
            value={valInput}
            onChange={setValInput}
            placeholder="Value (int)"
            ariaLabel="BST node value"
            onEnter={() => handleWithVal('insert')}
          />
          <ControlButton
            label="Insert"
            variant="primary"
            disabled={isAnimating}
            onClick={() => handleWithVal('insert')}
          />
          <ControlButton
            label="Delete"
            disabled={isAnimating}
            onClick={() => handleWithVal('delete')}
          />
          <ControlButton
            label="Search"
            disabled={isAnimating}
            onClick={() => handleWithVal('search')}
          />
          <ControlButton
            label="Inorder"
            disabled={isAnimating}
            onClick={() => onCommand('inorder')}
          />
          <ControlButton
            label="Preorder"
            disabled={isAnimating}
            onClick={() => onCommand('preorder')}
          />
          <ControlButton
            label="Postorder"
            disabled={isAnimating}
            onClick={() => onCommand('postorder')}
          />
          <div className="ml-auto">
            <ControlButton label="[ Clear ]" onClick={() => onCommand('clear')} />
          </div>
        </>
      }
    >
      {state.rootId === null || state.nodes.length === 0 ? (
        <EmptyStage detail="root = NULL · 0 BSTNode allocations" />
      ) : (
        <div className="flex flex-col items-center gap-5 w-full">
          <svg
            viewBox={`0 0 ${layout.width} ${layout.height}`}
            className="w-full max-w-[740px] h-auto"
            role="img"
            aria-label="Binary Search Tree visualization"
          >
            {layout.edges.map((e) => {
              const highlightPrimary =
                traceMeta.activeIds.includes(e.fromId) ||
                traceMeta.activeIds.includes(e.toId);
              const highlightSecondary =
                !highlightPrimary &&
                (traceMeta.secondaryIds.includes(e.fromId) ||
                  traceMeta.secondaryIds.includes(e.toId));
              return (
                <line
                  key={`${e.fromId}-${e.toId}`}
                  x1={e.x1}
                  y1={e.y1}
                  x2={e.x2}
                  y2={e.y2}
                  stroke={
                    highlightPrimary
                      ? '#eb5e28'
                      : highlightSecondary
                      ? '#00afb9'
                      : 'var(--border-subtle)'
                  }
                  strokeWidth={highlightPrimary ? 2.4 : highlightSecondary ? 2 : 1.5}
                />
              );
            })}
            {layout.nodes.map((node) => {
              const isActive = traceMeta.activeIds.includes(node.id);
              const isSecondary = traceMeta.secondaryIds.includes(node.id);
              return (
                <g key={node.id} data-testid={`bst-node-${node.value}`}>
                  <circle
                    cx={node.x}
                    cy={node.y}
                    r={22}
                    fill={
                      isActive
                        ? '#eb5e28'
                        : isSecondary
                        ? '#00afb9'
                        : 'var(--bg-surface)'
                    }
                    stroke={
                      isActive
                        ? '#eb5e28'
                        : isSecondary
                        ? '#00afb9'
                        : 'var(--text-primary)'
                    }
                    strokeWidth={isSecondary ? 2.5 : 1.5}
                  />
                  <text
                    x={node.x}
                    y={node.y + 4}
                    textAnchor="middle"
                    fill={isActive || isSecondary ? '#252422' : 'var(--text-primary)'}
                    className="font-mono text-xs font-semibold"
                  >
                    {node.value}
                  </text>
                </g>
              );
            })}
          </svg>

          {traceMeta.traversal && (
            <div
              data-testid="bst-traversal-order"
              className="w-full max-w-[740px] border border-[var(--border-subtle)] border-l-2 border-l-[#eb5e28] bg-[var(--bg-surface)] p-3 text-xs font-mono flex items-center gap-2 flex-wrap"
            >
              <span className="px-1.5 py-0.5 bg-[#00afb9] text-[#252422] font-bold">
                {traceMeta.traversal.mode} Traversal
              </span>
              <span className="font-semibold text-[var(--text-primary)]">
                {traceMeta.traversal.order.join(' -> ')}
              </span>
            </div>
          )}
        </div>
      )}
    </StageFrame>
  );
}
