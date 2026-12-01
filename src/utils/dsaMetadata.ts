import type { AllStates, ModuleId } from '../types/dsa';

export type ModuleGroup = 'Linear & Queues' | 'Linked Memory' | 'Trees, Graphs & Parsing';

export interface ModuleDefinition {
  id: ModuleId;
  title: string;
  group: ModuleGroup;
  subtitle: string;
  cardSummary: string;
  howItWorks: string;
  whereUsed: string[];
  advantages: string[];
  cMemoryNote: string;
  cLogicCode: string;
}

export const MODULES: ModuleDefinition[] = [
  {
    id: 'queue',
    title: 'Queue',
    group: 'Linear & Queues',
    subtitle: 'FIFO Linear Buffer',
    cardSummary: 'First-In, First-Out buffer tracked by FRONT and REAR cursors.',
    howItWorks:
      'Elements are appended at the REAR index and removed strictly from the FRONT index (index 0). When an element is dequeued, remaining elements shift forward so FRONT stays aligned.',
    whereUsed: [
      'Operating system job and print spooling',
      'Breadth-First Search (BFS) traversal frontier',
      'Asynchronous I/O request buffering',
    ],
    advantages: [
      'Guarantees strict arrival-order fairness (FIFO)',
      'Simple contiguous memory layout with high cache locality',
      'Predictable FRONT and REAR boundary tracking',
    ],
    cMemoryNote: 'Contiguous int[5] array managed by front and rear index pointers.',
    cLogicCode: `#define QUEUE_CAP 5

void enqueue(Queue *q, int val) {
  if (q->size == QUEUE_CAP) return; // Overflow
  if (q->size == 0) q->front = 0;
  q->rear = q->size;
  q->items[q->size++] = val;
}

int dequeue(Queue *q) {
  if (q->size == 0) return -1; // Underflow
  int val = q->items[0];
  for (int i = 0; i < q->size - 1; i++)
    q->items[i] = q->items[i + 1];
  q->size--;
  if (q->size == 0) q->front = q->rear = -1;
  else q->rear = q->size - 1;
  return val;
}`,
  },
  {
    id: 'circular_queue',
    title: 'Circular Queue',
    group: 'Linear & Queues',
    subtitle: 'Modulo Ring Buffer',
    cardSummary: 'Fixed-size ring buffer wrapping REAR and FRONT modulo capacity.',
    howItWorks:
      'Instead of shifting elements on dequeue, FRONT and REAR advance around a fixed 5-slot ring using (index + 1) % 5. Once REAR reaches slot 4 and slot 0 is free, it wraps seamlessly back to 0.',
    whereUsed: [
      'Audio/video streaming and DMA ring buffers',
      'CPU round-robin time-slice schedulers',
      'Embedded UART serial receive buffers',
    ],
    advantages: [
      'Reuses freed front slots with zero element shifting',
      'Fixed bounded memory footprint with zero dynamic allocation',
      'Constant-time enqueue and dequeue pointer updates',
    ],
    cMemoryNote: '5-slot ring int[5] with modulo wrap-around (rear + 1) % 5.',
    cLogicCode: `#define CQUEUE_CAP 5

void cq_enqueue(CircularQueue *cq, int val) {
  if (cq->size == CQUEUE_CAP) return; // Ring full
  if (cq->size == 0) cq->front = 0;
  cq->rear = (cq->rear + 1) % CQUEUE_CAP;
  cq->items[cq->rear] = val;
  cq->size++;
}

int cq_dequeue(CircularQueue *cq) {
  if (cq->size == 0) return -1; // Ring empty
  int val = cq->items[cq->front];
  cq->size--;
  if (cq->size == 0) cq->front = cq->rear = -1;
  else cq->front = (cq->front + 1) % CQUEUE_CAP;
  return val;
}`,
  },
  {
    id: 'priority_queue',
    title: 'Priority Queue',
    group: 'Linear & Queues',
    subtitle: 'Urgency-Ordered Buffer',
    cardSummary: 'Every item carries a priority key; highest urgency exits first.',
    howItWorks:
      'Each entry stores both a value and a numeric priority (lower number = higher urgency). On enqueue, existing lower-priority items shift right so the highest-priority item always sits at index 0.',
    whereUsed: [
      'Operating system real-time task schedulers',
      'Network packet QoS routing and bandwidth shaping',
      'Event-driven discrete simulation engines',
    ],
    advantages: [
      'Immediate access to the highest-priority item at index 0',
      'Deterministic ordering even when items arrive out of sequence',
      'Preserves relative arrival order among equal priorities',
    ],
    cMemoryNote: 'Ordered struct { int value; int priority; }[5] buffer in C.',
    cLogicCode: `#define PQUEUE_CAP 5

void pq_enqueue(PriorityQueue *pq, int val, int prio) {
  if (pq->size == PQUEUE_CAP) return;
  int i = pq->size - 1;
  while (i >= 0 && pq->items[i].priority > prio) {
    pq->items[i + 1] = pq->items[i];
    i--;
  }
  pq->items[i + 1] = (PQItem){ .value = val, .priority = prio };
  pq->size++;
}

PQItem pq_dequeue(PriorityQueue *pq) {
  PQItem top = pq->items[0];
  for (int i = 0; i < pq->size - 1; i++)
    pq->items[i] = pq->items[i + 1];
  pq->size--;
  return top;
}`,
  },
  {
    id: 'stack',
    title: 'Stack',
    group: 'Linear & Queues',
    subtitle: 'LIFO Fixed Bucket (Max 5)',
    cardSummary: 'Last-In, First-Out 5-slot container demonstrating Overflow & Underflow.',
    howItWorks:
      'Starts empty with top = -1 across a fixed 5-slot frame (indices 0..4). Pushing increments top; popping decrements top. Pushing when top == 4 triggers Stack Overflow, and popping when top == -1 triggers Stack Underflow.',
    whereUsed: [
      'C function call frames and local variable unwinding',
      'Undo / Redo history stacks in editors',
      'Expression parsing and Depth-First Search (DFS)',
    ],
    advantages: [
      'Minimal pointer overhead — tracked by a single TOP index',
      'Natural reversal and nested scope matching (LIFO)',
      'Instant Overflow and Underflow boundary detection',
    ],
    cMemoryNote: 'Fixed 5-slot int[5] stack buffer initialized at top = -1.',
    cLogicCode: `#define STACK_CAP 5

void push(Stack *s, int val) {
  if (s->top >= STACK_CAP - 1) {
    printf("STACK OVERFLOW\\n");
    return;
  }
  s->items[++(s->top)] = val;
}

int pop(Stack *s) {
  if (s->top < 0) {
    printf("STACK UNDERFLOW\\n");
    return -1;
  }
  return s->items[(s->top)--];
}`,
  },
  {
    id: 'array',
    title: 'Array',
    group: 'Linear & Queues',
    subtitle: 'Contiguous Indexed Memory',
    cardSummary: 'Contiguous slots supporting shifting, Linear, and Binary Search.',
    howItWorks:
      'Elements reside side-by-side in contiguous memory slots indexed 0 to length-1. Inserting or deleting shifts neighboring cells, while Binary Search halves the [low..high] search interval on sorted arrays.',
    whereUsed: [
      'Lookup tables, matrices, and pixel framebuffers',
      'Backing storage for heaps, hash buckets, and dynamic vectors',
      'Sorted index tables queried with Binary Search',
    ],
    advantages: [
      'Direct random access to any index in one address calculation',
      'Zero per-element pointer memory overhead',
      'CPU hardware prefetching makes sequential scans very fast',
    ],
    cMemoryNote: 'Contiguous int[5] block tracked by length counter.',
    cLogicCode: `int binary_search(const int *arr, int n, int target) {
  int low = 0, high = n - 1;
  while (low <= high) {
    int mid = low + (high - low) / 2;
    if (arr[mid] == target) return mid;
    if (arr[mid] < target) low = mid + 1;
    else high = mid - 1;
  }
  return -1;
}`,
  },
  {
    id: 'linked_list',
    title: 'Singly Linked List',
    group: 'Linked Memory',
    subtitle: 'Forward Heap Chain',
    cardSummary: 'Heap-allocated [DATA | NEXT] nodes linked forward to NULL.',
    howItWorks:
      'Each node is allocated independently on the C heap using malloc() and holds a value plus a single next pointer to the following node, terminating at NULL. Head insertions only rewire one pointer.',
    whereUsed: [
      'Adjacency lists in sparse graph representations',
      'Free-list memory allocators and hash chaining',
      'Dynamic queues and stacks without fixed capacity',
    ],
    advantages: [
      'Grows and shrinks dynamically without contiguous reallocation',
      'Inserting or removing at HEAD requires zero element shifting',
      'Only stores one pointer per node alongside data',
    ],
    cMemoryNote: 'Heap-allocated ListNode { int value; ListNode *next; } structs.',
    cLogicCode: `typedef struct ListNode {
  int value;
  struct ListNode *next;
} ListNode;

void insert_head(ListNode **head, int val) {
  ListNode *node = malloc(sizeof(ListNode));
  node->value = val;
  node->next = *head;
  *head = node;
}`,
  },
  {
    id: 'doubly_linked_list',
    title: 'Doubly Linked List',
    group: 'Linked Memory',
    subtitle: 'Bidirectional Heap Chain',
    cardSummary: 'Heap-allocated [PREV | DATA | NEXT] nodes navigable both ways.',
    howItWorks:
      'Each DListNode stores both prev and next pointers alongside explicit HEAD and TAIL pointers. Nodes can be inserted at either end directly and traversed forward from HEAD or backward from TAIL.',
    whereUsed: [
      'Browser back/forward navigation history',
      'LRU (Least Recently Used) cache eviction lists',
      'Music playlists and text-editor undo chains',
    ],
    advantages: [
      'Bidirectional traversal (HEAD->TAIL and TAIL->HEAD)',
      'Direct O(1) insertion at both HEAD and TAIL',
      'Deleting a known node updates neighbors without rescanning from HEAD',
    ],
    cMemoryNote: 'Heap-allocated DListNode structs with prev & next C pointers.',
    cLogicCode: `typedef struct DListNode {
  int value;
  struct DListNode *prev, *next;
} DListNode;

void dll_insert_tail(DListNode **head, DListNode **tail, int val) {
  DListNode *n = malloc(sizeof(DListNode));
  n->value = val;
  n->next = NULL;
  n->prev = *tail;
  if (*tail) (*tail)->next = n;
  else *head = n;
  *tail = n;
}`,
  },
  {
    id: 'graph',
    title: 'Graphs',
    group: 'Trees, Graphs & Parsing',
    subtitle: 'Adjacency Network & BFS / DFS',
    cardSummary: 'Manual vertex/edge builder with live Queue BFS and Stack DFS.',
    howItWorks:
      'Starts with 0 vertices and 0 edges. Edges are recorded in a symmetric adjacency matrix. BFS explores level-by-level via a Queue, while DFS dives down each branch via a Stack.',
    whereUsed: [
      'Social networks, dependency graphs, and package resolvers',
      'Network topology discovery and reachability checks',
      'Web crawlers and connected-component analysis',
    ],
    advantages: [
      'Models arbitrary many-to-many relationships directly',
      'BFS finds shortest unweighted hop paths systematically',
      'DFS detects cycles and topological ordering with minimal memory',
    ],
    cMemoryNote: '16x16 boolean adjacency matrix in C with explicit BFS/DFS buffers.',
    cLogicCode: `void bfs(Graph *g, int start) {
  bool visited[16] = {false};
  int q[16], head = 0, tail = 0;
  visited[start] = true;
  q[tail++] = start;
  while (head < tail) {
    int u = q[head++];
    for (int v = 0; v < g->n; v++) {
      if (g->adj[u][v] && !visited[v]) {
        visited[v] = true;
        q[tail++] = v;
      }
    }
  }
}`,
  },
  {
    id: 'bst',
    title: 'Binary Search Tree',
    group: 'Trees, Graphs & Parsing',
    subtitle: 'Ordered Pointer Tree',
    cardSummary: 'Ordered binary tree supporting search, successor delete, and traversals.',
    howItWorks:
      'Every BSTNode keeps values smaller than itself in its left subtree and larger values in its right subtree. Inorder traversal visits keys in sorted ascending order; two-child deletion promotes the inorder successor.',
    whereUsed: [
      'In-memory sorted maps, sets, and interval indexes',
      'Compiler symbol tables and auto-complete dictionaries',
      'Database range queries and ordered iterators',
    ],
    advantages: [
      'Maintains sorted order dynamically as keys are inserted or deleted',
      'Each comparison eliminates an entire left or right subtree',
      'Inorder traversal yields sorted output without an extra sort pass',
    ],
    cMemoryNote: 'Heap-allocated BSTNode structs with left and right C pointers.',
    cLogicCode: `BSTNode *bst_insert(BSTNode *root, int val) {
  if (!root) return new_bst_node(val);
  if (val < root->value)
    root->left = bst_insert(root->left, val);
  else if (val > root->value)
    root->right = bst_insert(root->right, val);
  return root;
}`,
  },
  {
    id: 'infix',
    title: 'Infix to Postfix',
    group: 'Trees, Graphs & Parsing',
    subtitle: 'Shunting-Yard Stack Parser',
    cardSummary: 'Token-by-token expression converter powered by an operator stack.',
    howItWorks:
      'Scans an algebraic expression left-to-right. Operands pass straight to the postfix output, parentheses group sub-expressions, and operators compare precedence against the top of the C operator stack.',
    whereUsed: [
      'Compiler arithmetic parsers and bytecode generators',
      'Spreadsheet formula evaluators and scientific calculators',
      'Stack-based virtual machines (JVM, WebAssembly, PostScript)',
    ],
    advantages: [
      'Eliminates parentheses completely in the resulting postfix output',
      'Single left-to-right pass over tokens in linear time',
      'Postfix expressions evaluate unambiguously with one value stack',
    ],
    cMemoryNote: 'Char stack op_stack[128] and output buffer postfix[256] in C.',
    cLogicCode: `for (int i = 0; tokens[i]; i++) {
  char c = tokens[i];
  if (isalnum(c)) emit_postfix(c);
  else if (c == '(') push_op(c);
  else if (c == ')') {
    while (peek_op() != '(') emit_postfix(pop_op());
    pop_op(); // discard '('
  } else {
    while (top >= 0 && prec(peek_op()) >= prec(c))
      emit_postfix(pop_op());
    push_op(c);
  }
}`,
  },
];

export const EMPTY_INITIAL_STATES: AllStates = {
  queue: { items: [], front: -1, rear: -1, size: 0, capacity: 5 },
  circular_queue: {
    slots: [null, null, null, null, null],
    front: -1,
    rear: -1,
    size: 0,
    capacity: 5,
  },
  priority_queue: { size: 0, capacity: 5, items: [] },
  stack: { items: [], top: -1, size: 0, capacity: 5 },
  linked_list: { headAddr: 'NULL', size: 0, nodes: [] },
  doubly_linked_list: { headAddr: 'NULL', tailAddr: 'NULL', size: 0, nodes: [] },
  array: { items: [], length: 0, capacity: 5 },
  graph: { numVertices: 0, numEdges: 0, vertices: [], edges: [] },
  bst: { rootId: null, size: 0, nodes: [] },
  infix: { expression: '', currentIndex: -1, tokens: [], stack: [], postfix: '' },
};

export function getModuleById(id: ModuleId): ModuleDefinition {
  const found = MODULES.find((m) => m.id === id);
  return found ?? MODULES[0];
}
