import type { BstNodeData, GraphVertex } from '../types/dsa';

export interface PositionedNode {
  id: number;
  value: number;
  addr?: string;
  x: number;
  y: number;
}

export interface PositionedEdge {
  fromId: number;
  toId: number;
  x1: number;
  y1: number;
  x2: number;
  y2: number;
}

export interface TreeLayoutResult {
  nodes: PositionedNode[];
  edges: PositionedEdge[];
  width: number;
  height: number;
}

export function computeBstLayout(
  rootId: number | null,
  rawNodes: BstNodeData[],
  width = 760,
  levelHeight = 76
): TreeLayoutResult {
  if (rootId === null || rawNodes.length === 0) {
    return { nodes: [], edges: [], width, height: 280 };
  }

  const byId = new Map<number, BstNodeData>();
  for (const n of rawNodes) {
    byId.set(n.id, n);
  }

  const slots = new Map<number, { col: number; depth: number }>();
  let counter = 0;
  let maxDepth = 0;

  function inorderAssign(nodeId: number | null, depth: number): void {
    if (nodeId === null) return;
    const node = byId.get(nodeId);
    if (!node) return;
    inorderAssign(node.leftId, depth + 1);
    slots.set(node.id, { col: counter++, depth });
    if (depth > maxDepth) maxDepth = depth;
    inorderAssign(node.rightId, depth + 1);
  }

  inorderAssign(rootId, 0);

  const totalCols = Math.max(counter, 1);
  const padX = 56;
  const padY = 44;
  const usableW = Math.max(width - padX * 2, 120);

  const posMap = new Map<number, PositionedNode>();
  const nodes: PositionedNode[] = [];

  for (const n of rawNodes) {
    const slot = slots.get(n.id);
    if (!slot) continue;
    const x =
      totalCols === 1
        ? width / 2
        : padX + (slot.col / (totalCols - 1)) * usableW;
    const y = padY + slot.depth * levelHeight;
    const positioned: PositionedNode = {
      id: n.id,
      value: n.value,
      addr: n.addr,
      x,
      y,
    };
    posMap.set(n.id, positioned);
    nodes.push(positioned);
  }

  const edges: PositionedEdge[] = [];
  for (const n of rawNodes) {
    const p = posMap.get(n.id);
    if (!p) continue;
    if (n.leftId !== null) {
      const c = posMap.get(n.leftId);
      if (c) edges.push({ fromId: p.id, toId: c.id, x1: p.x, y1: p.y, x2: c.x, y2: c.y });
    }
    if (n.rightId !== null) {
      const c = posMap.get(n.rightId);
      if (c) edges.push({ fromId: p.id, toId: c.id, x1: p.x, y1: p.y, x2: c.x, y2: c.y });
    }
  }

  const height = Math.max(280, padY * 2 + maxDepth * levelHeight + 24);
  return { nodes, edges, width, height };
}

export interface CircularSlotPos {
  index: number;
  x: number;
  y: number;
  labelX: number;
  labelY: number;
}

export function computeCircularRingLayout(
  capacity = 5,
  cx = 190,
  cy = 160,
  radius = 104
): CircularSlotPos[] {
  const result: CircularSlotPos[] = [];
  for (let i = 0; i < capacity; i++) {
    const angle = -Math.PI / 2 + (i * 2 * Math.PI) / capacity;
    result.push({
      index: i,
      x: Math.round((cx + radius * Math.cos(angle)) * 100) / 100,
      y: Math.round((cy + radius * Math.sin(angle)) * 100) / 100,
      labelX: Math.round((cx + (radius + 38) * Math.cos(angle)) * 100) / 100,
      labelY: Math.round((cy + (radius + 38) * Math.sin(angle)) * 100) / 100,
    });
  }
  return result;
}

export interface GraphPositionedVertex {
  id: number;
  label: string;
  x: number;
  y: number;
}

export function computeGraphLayout(
  vertices: GraphVertex[],
  width = 720,
  height = 340
): GraphPositionedVertex[] {
  const n = vertices.length;
  if (n === 0) return [];
  const cx = width / 2;
  const cy = height / 2;
  if (n === 1) {
    return [{ id: vertices[0].id, label: vertices[0].label, x: cx, y: cy }];
  }
  const rx = Math.min(width, height) * 0.36;
  const ry = Math.min(width, height) * 0.36;

  return vertices.map((v, idx) => {
    const angle = -Math.PI / 2 + (idx * 2 * Math.PI) / n;
    return {
      id: v.id,
      label: v.label,
      x: Math.round((cx + rx * Math.cos(angle)) * 100) / 100,
      y: Math.round((cy + ry * Math.sin(angle)) * 100) / 100,
    };
  });
}
