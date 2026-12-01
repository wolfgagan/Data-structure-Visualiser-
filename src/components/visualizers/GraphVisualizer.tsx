import { useMemo, useState } from 'react';
import type { ActiveTraceMeta } from '../../hooks/useCBackend';
import type { GraphState } from '../../types/dsa';
import { computeGraphLayout } from '../../utils/treeLayout';
import { ControlButton, EmptyStage, MonoInput, StageFrame } from './StageControls';

interface GraphVisualizerProps {
  state: GraphState;
  traceMeta: ActiveTraceMeta;
  isAnimating: boolean;
  onCommand: (action: string, params?: Record<string, string | number>) => void;
}

export function GraphVisualizer({
  state,
  traceMeta,
  isAnimating,
  onCommand,
}: GraphVisualizerProps) {
  const [vertexLabel, setVertexLabel] = useState('');
  const [fromLabel, setFromLabel] = useState('');
  const [toLabel, setToLabel] = useState('');
  const [startLabel, setStartLabel] = useState('');

  const positions = useMemo(
    () => computeGraphLayout(state.vertices, 700, 310),
    [state.vertices]
  );

  const posById = useMemo(() => {
    const map = new Map<number, { x: number; y: number; label: string }>();
    for (const p of positions) map.set(p.id, p);
    return map;
  }, [positions]);

  const visitedSet = useMemo(() => {
    return new Set(traceMeta.aux?.visited ?? []);
  }, [traceMeta.aux]);

  const handleAddVertex = () => {
    const trimmed = vertexLabel.trim();
    onCommand('add_vertex', { label: trimmed });
    if (trimmed) setVertexLabel('');
  };

  return (
    <StageFrame
      controls={
        <div className="flex flex-wrap items-center gap-2.5 w-full">
          <div className="flex items-center gap-2">
            <MonoInput
              value={vertexLabel}
              onChange={setVertexLabel}
              placeholder="Vertex (e.g. A)"
              ariaLabel="New vertex label"
              widthClass="w-32"
              onEnter={handleAddVertex}
            />
            <ControlButton
              label="Add Vertex"
              variant="primary"
              disabled={isAnimating}
              onClick={handleAddVertex}
            />
          </div>

          <span className="text-[var(--text-muted)] hidden sm:inline">|</span>

          <div className="flex items-center gap-2">
            <MonoInput
              value={fromLabel}
              onChange={setFromLabel}
              placeholder="From"
              ariaLabel="Edge source vertex"
              widthClass="w-20"
            />
            <MonoInput
              value={toLabel}
              onChange={setToLabel}
              placeholder="To"
              ariaLabel="Edge target vertex"
              widthClass="w-20"
            />
            <ControlButton
              label="Add Edge"
              disabled={isAnimating}
              onClick={() => onCommand('add_edge', { from: fromLabel.trim(), to: toLabel.trim() })}
            />
            <ControlButton
              label="Remove Edge"
              disabled={isAnimating}
              onClick={() =>
                onCommand('remove_edge', { from: fromLabel.trim(), to: toLabel.trim() })
              }
            />
          </div>

          <span className="text-[var(--text-muted)] hidden sm:inline">|</span>

          <div className="flex items-center gap-2">
            <MonoInput
              value={startLabel}
              onChange={setStartLabel}
              placeholder="Start"
              ariaLabel="Traversal start vertex"
              widthClass="w-20"
            />
            <ControlButton
              label="Run BFS"
              disabled={isAnimating}
              onClick={() => onCommand('bfs', { start: startLabel.trim() })}
            />
            <ControlButton
              label="Run DFS"
              disabled={isAnimating}
              onClick={() => onCommand('dfs', { start: startLabel.trim() })}
            />
          </div>

          <div className="ml-auto">
            <ControlButton label="[ Clear ]" onClick={() => onCommand('clear')} />
          </div>
        </div>
      }
    >
      {state.numVertices === 0 ? (
        <EmptyStage detail="0 vertices · 0 edges · Add vertices and edges manually" />
      ) : (
        <div className="flex flex-col items-center gap-5 w-full">
          <svg
            viewBox="0 0 700 310"
            className="w-full max-w-[700px] h-auto"
            role="img"
            aria-label="Graph topology and traversal visualization"
          >
            {state.edges.map((e) => {
              const p1 = posById.get(e.from);
              const p2 = posById.get(e.to);
              if (!p1 || !p2) return null;
              const isPrimaryEdge =
                (traceMeta.activeIds.includes(e.from) && traceMeta.secondaryIds.includes(e.to)) ||
                (traceMeta.activeIds.includes(e.to) && traceMeta.secondaryIds.includes(e.from)) ||
                (traceMeta.activeIds.includes(e.from) && traceMeta.activeIds.includes(e.to));
              const isSecondaryEdge =
                !isPrimaryEdge &&
                (traceMeta.secondaryIds.includes(e.from) || traceMeta.secondaryIds.includes(e.to));
              return (
                <line
                  key={`${e.from}-${e.to}`}
                  x1={p1.x}
                  y1={p1.y}
                  x2={p2.x}
                  y2={p2.y}
                  stroke={
                    isPrimaryEdge
                      ? '#eb5e28'
                      : isSecondaryEdge
                      ? '#00afb9'
                      : 'var(--border-subtle)'
                  }
                  strokeWidth={isPrimaryEdge ? 2.8 : isSecondaryEdge ? 2.2 : 1.5}
                />
              );
            })}

            {positions.map((v) => {
              const isActive = traceMeta.activeIds.includes(v.id);
              const isSecondary = traceMeta.secondaryIds.includes(v.id);
              const isVisited = visitedSet.has(v.label);
              return (
                <g key={v.id} data-testid={`graph-vertex-${v.label}`}>
                  <circle
                    cx={v.x}
                    cy={v.y}
                    r={24}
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
                        : isSecondary || isVisited
                        ? '#00afb9'
                        : 'var(--text-primary)'
                    }
                    strokeWidth={isSecondary || isVisited ? 2.5 : 1.5}
                  />
                  <text
                    x={v.x}
                    y={v.y + 4}
                    textAnchor="middle"
                    fill={isActive || isSecondary ? '#252422' : 'var(--text-primary)'}
                    className="font-mono text-xs font-semibold"
                  >
                    {v.label}
                  </text>
                </g>
              );
            })}
          </svg>

          {/* Live Queue / Stack and Visited Order during BFS / DFS */}
          {traceMeta.aux && (
            <div
              data-testid="graph-aux-panel"
              className="w-full max-w-[700px] border border-[var(--border-subtle)] bg-[var(--bg-surface)] p-3 grid grid-cols-1 sm:grid-cols-2 gap-3 text-xs font-mono"
            >
              <div className="pl-2.5 border-l-2 border-[#00afb9]">
                <span className="text-[var(--text-muted)]">
                  {traceMeta.aux.mode === 'BFS' ? 'BFS Queue: ' : 'DFS Stack: '}
                </span>
                <span className="font-semibold text-[var(--text-primary)]">
                  [{traceMeta.aux.container.join(', ')}]
                </span>
              </div>
              <div className="pl-2.5 border-l-2 border-[#eb5e28]">
                <span className="text-[var(--text-muted)]">Visited Order: </span>
                <span className="font-semibold text-[var(--text-primary)]">
                  {traceMeta.aux.visited.length > 0
                    ? traceMeta.aux.visited.join(' -> ')
                    : '—'}
                </span>
              </div>
            </div>
          )}
        </div>
      )}
    </StageFrame>
  );
}
