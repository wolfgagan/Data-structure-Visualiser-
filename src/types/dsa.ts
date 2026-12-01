export type ModuleId =
  | 'queue'
  | 'circular_queue'
  | 'priority_queue'
  | 'stack'
  | 'linked_list'
  | 'doubly_linked_list'
  | 'array'
  | 'graph'
  | 'bst'
  | 'infix';

export interface QueueState {
  items: number[];
  front: number;
  rear: number;
  size: number;
  capacity: number;
}

export interface CircularQueueState {
  slots: Array<number | null>;
  front: number;
  rear: number;
  size: number;
  capacity: number;
}

export interface PriorityQueueItem {
  value: number;
  priority: number;
}

export interface PriorityQueueState {
  size: number;
  capacity: number;
  items: PriorityQueueItem[];
}

export interface StackState {
  items: number[];
  top: number;
  size: number;
  capacity: number;
}

export interface LinkedListNode {
  id: number;
  value: number;
  addr: string;
  nextAddr: string;
}

export interface LinkedListState {
  headAddr: string;
  size: number;
  nodes: LinkedListNode[];
}

export interface DoublyLinkedListNode {
  id: number;
  value: number;
  addr: string;
  prevAddr: string;
  nextAddr: string;
}

export interface DoublyLinkedListState {
  headAddr: string;
  tailAddr: string;
  size: number;
  nodes: DoublyLinkedListNode[];
}

export interface ArrayState {
  items: number[];
  length: number;
  capacity: number;
}

export interface GraphVertex {
  id: number;
  label: string;
}

export interface GraphEdge {
  from: number;
  to: number;
}

export interface GraphState {
  numVertices: number;
  numEdges: number;
  vertices: GraphVertex[];
  edges: GraphEdge[];
}

export interface BstNodeData {
  id: number;
  value: number;
  leftId: number | null;
  rightId: number | null;
  addr: string;
}

export interface BstState {
  rootId: number | null;
  size: number;
  nodes: BstNodeData[];
}

export interface InfixState {
  expression: string;
  currentIndex: number;
  tokens: string[];
  stack: string[];
  postfix: string;
}

export interface AllStates {
  queue: QueueState;
  circular_queue: CircularQueueState;
  priority_queue: PriorityQueueState;
  stack: StackState;
  linked_list: LinkedListState;
  doubly_linked_list: DoublyLinkedListState;
  array: ArrayState;
  graph: GraphState;
  bst: BstState;
  infix: InfixState;
}

export interface TraceFrame<T = unknown> {
  step: number;
  status: 'step' | 'found' | 'not_found' | 'error' | 'done';
  narration: string;
  activeIds: number[];
  secondaryIds: number[];
  state: T;
  stackEvent?: 'OVERFLOW' | 'UNDERFLOW';
  pointers?: {
    low: number;
    mid: number;
    high: number;
  };
  aux?: {
    mode: 'BFS' | 'DFS';
    container: string[];
    visited: string[];
  };
  traversal?: {
    mode: 'Inorder' | 'Preorder' | 'Postorder';
    order: number[];
  };
}

export interface CInitMessage {
  type: 'init';
  states: AllStates;
  requestId?: string;
}

export interface CTraceMessage {
  type: 'trace';
  module: ModuleId;
  action: string;
  requestId?: string;
  frames: TraceFrame[];
  state: AllStates[ModuleId];
}

export type CServerMessage = CInitMessage | CTraceMessage;
