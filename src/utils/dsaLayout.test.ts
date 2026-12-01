import test from 'node:test';
import assert from 'node:assert/strict';
import { EMPTY_INITIAL_STATES, MODULES } from './dsaMetadata';
import {
  computeBstLayout,
  computeCircularRingLayout,
  computeGraphLayout,
} from './treeLayout';

test('module catalog includes all 10 requested modules and excludes Min-Heap, Message Queue, and Dijkstra', () => {
  assert.equal(MODULES.length, 10);
  const ids = MODULES.map((m) => m.id);
  assert.deepEqual(ids, [
    'queue',
    'circular_queue',
    'priority_queue',
    'stack',
    'array',
    'linked_list',
    'doubly_linked_list',
    'graph',
    'bst',
    'infix',
  ]);
  for (const m of MODULES) {
    assert.equal(m.title.toLowerCase().includes('heap'), false);
    assert.equal(m.title.toLowerCase().includes('dijkstra'), false);
    assert.equal(m.title.toLowerCase().includes('message queue'), false);
    assert.ok(m.howItWorks.length > 20);
    assert.ok(m.whereUsed.length >= 2);
    assert.ok(m.advantages.length >= 2);
    assert.ok(m.cLogicCode.length > 20);
  }
});

test('all initial states start 100% empty and bounded linear structures have capacity 5', () => {
  assert.equal(EMPTY_INITIAL_STATES.queue.size, 0);
  assert.equal(EMPTY_INITIAL_STATES.queue.capacity, 5);
  assert.equal(EMPTY_INITIAL_STATES.circular_queue.size, 0);
  assert.equal(EMPTY_INITIAL_STATES.circular_queue.capacity, 5);
  assert.equal(EMPTY_INITIAL_STATES.circular_queue.slots.length, 5);
  assert.equal(EMPTY_INITIAL_STATES.priority_queue.size, 0);
  assert.equal(EMPTY_INITIAL_STATES.priority_queue.capacity, 5);
  assert.equal(EMPTY_INITIAL_STATES.stack.top, -1);
  assert.equal(EMPTY_INITIAL_STATES.stack.capacity, 5);
  assert.equal(EMPTY_INITIAL_STATES.linked_list.headAddr, 'NULL');
  assert.equal(EMPTY_INITIAL_STATES.doubly_linked_list.headAddr, 'NULL');
  assert.equal(EMPTY_INITIAL_STATES.doubly_linked_list.tailAddr, 'NULL');
  assert.equal(EMPTY_INITIAL_STATES.array.length, 0);
  assert.equal(EMPTY_INITIAL_STATES.array.capacity, 5);
  assert.equal(EMPTY_INITIAL_STATES.graph.numVertices, 0);
  assert.equal(EMPTY_INITIAL_STATES.bst.rootId, null);
  assert.equal(EMPTY_INITIAL_STATES.infix.expression, '');
});

test('computeBstLayout assigns strictly increasing x coordinates in-order', () => {
  const layout = computeBstLayout(1, [
    { id: 1, value: 50, leftId: 2, rightId: 3, addr: '0x1' },
    { id: 2, value: 30, leftId: null, rightId: null, addr: '0x2' },
    { id: 3, value: 70, leftId: null, rightId: null, addr: '0x3' },
  ]);
  assert.equal(layout.nodes.length, 3);
  assert.equal(layout.edges.length, 2);
  const left = layout.nodes.find((n) => n.id === 2)!;
  const root = layout.nodes.find((n) => n.id === 1)!;
  const right = layout.nodes.find((n) => n.id === 3)!;
  assert.ok(left.x < root.x && root.x < right.x);
});

test('computeCircularRingLayout places 5 ring slots with no overlap', () => {
  const ring = computeCircularRingLayout(5);
  assert.equal(ring.length, 5);
  for (let i = 0; i < ring.length; i++) {
    for (let j = i + 1; j < ring.length; j++) {
      const dist = Math.hypot(ring[i].x - ring[j].x, ring[i].y - ring[j].y);
      assert.ok(dist > 45);
    }
  }
});

test('computeGraphLayout places vertices without overlap', () => {
  const pts = computeGraphLayout([
    { id: 0, label: 'A' },
    { id: 1, label: 'B' },
    { id: 2, label: 'C' },
    { id: 3, label: 'D' },
  ]);
  assert.equal(pts.length, 4);
  for (let i = 0; i < pts.length; i++) {
    for (let j = i + 1; j < pts.length; j++) {
      const dist = Math.hypot(pts[i].x - pts[j].x, pts[i].y - pts[j].y);
      assert.ok(dist > 40);
    }
  }
});
