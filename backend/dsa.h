#ifndef DSA_MODULES_H
#define DSA_MODULES_H

#include "common.h"

#define QUEUE_CAP 5
#define CQUEUE_CAP 5
#define PQUEUE_CAP 5
#define STACK_CAP 5
#define ARRAY_CAP 5
#define GRAPH_MAX_VERTICES 16
#define INFIX_MAX_LEN 128

/* 1. Linear Queue */
typedef struct {
  int items[QUEUE_CAP];
  int front;
  int rear;
  int size;
} QueueDS;

void queue_init(QueueDS *q);
void queue_snapshot(const QueueDS *q, StrBuf *out);
void queue_exec(QueueDS *q, const char *action, const char *payload_json, TraceCtx *tc);

/* 2. Circular Queue */
typedef struct {
  int items[CQUEUE_CAP];
  bool occupied[CQUEUE_CAP];
  int front;
  int rear;
  int size;
} CircularQueueDS;

void cqueue_init(CircularQueueDS *cq);
void cqueue_snapshot(const CircularQueueDS *cq, StrBuf *out);
void cqueue_exec(CircularQueueDS *cq, const char *action, const char *payload_json, TraceCtx *tc);

/* 3. Priority Queue */
typedef struct {
  int value;
  int priority;
} PQItem;

typedef struct {
  PQItem items[PQUEUE_CAP];
  int size;
} PriorityQueueDS;

void pqueue_init(PriorityQueueDS *pq);
void pqueue_snapshot(const PriorityQueueDS *pq, StrBuf *out);
void pqueue_exec(PriorityQueueDS *pq, const char *action, const char *payload_json, TraceCtx *tc);

/* 4. Stack (Fixed capacity = 5) */
typedef struct {
  int items[STACK_CAP];
  int top;
} StackDS;

void stack_init(StackDS *s);
void stack_snapshot(const StackDS *s, StrBuf *out);
void stack_exec(StackDS *s, const char *action, const char *payload_json, TraceCtx *tc);

/* 5. Singly Linked List (heap-allocated nodes) */
typedef struct ListNode {
  int id;
  int value;
  struct ListNode *next;
} ListNode;

typedef struct {
  ListNode *head;
  int size;
  int next_id;
} LinkedListDS;

void ll_init(LinkedListDS *ll);
void ll_free(LinkedListDS *ll);
void ll_snapshot(const LinkedListDS *ll, StrBuf *out);
void ll_exec(LinkedListDS *ll, const char *action, const char *payload_json, TraceCtx *tc);

/* 6. Doubly Linked List (heap-allocated nodes with prev & next) */
typedef struct DListNode {
  int id;
  int value;
  struct DListNode *prev;
  struct DListNode *next;
} DListNode;

typedef struct {
  DListNode *head;
  DListNode *tail;
  int size;
  int next_id;
} DoublyLinkedListDS;

void dll_init(DoublyLinkedListDS *dll);
void dll_free(DoublyLinkedListDS *dll);
void dll_snapshot(const DoublyLinkedListDS *dll, StrBuf *out);
void dll_exec(DoublyLinkedListDS *dll, const char *action, const char *payload_json, TraceCtx *tc);

/* 7. Array */
typedef struct {
  int items[ARRAY_CAP];
  int length;
} ArrayDS;

void array_init(ArrayDS *a);
void array_snapshot(const ArrayDS *a, StrBuf *out);
void array_exec(ArrayDS *a, const char *action, const char *payload_json, TraceCtx *tc);

/* 8. Graph */
typedef struct {
  int id;
  char label[16];
} GraphVertex;

typedef struct {
  GraphVertex vertices[GRAPH_MAX_VERTICES];
  bool adj[GRAPH_MAX_VERTICES][GRAPH_MAX_VERTICES];
  int num_vertices;
  int num_edges;
} GraphDS;

void graph_init(GraphDS *g);
void graph_snapshot(const GraphDS *g, StrBuf *out);
void graph_exec(GraphDS *g, const char *action, const char *payload_json, TraceCtx *tc);

/* 9. Binary Search Tree (heap-allocated nodes) */
typedef struct BSTNode {
  int id;
  int value;
  struct BSTNode *left;
  struct BSTNode *right;
} BSTNode;

typedef struct {
  BSTNode *root;
  int size;
  int next_id;
} BSTDS;

void bst_init(BSTDS *t);
void bst_free(BSTDS *t);
void bst_snapshot(const BSTDS *t, StrBuf *out);
void bst_exec(BSTDS *t, const char *action, const char *payload_json, TraceCtx *tc);

/* 10. Infix to Postfix (C Char Stack) */
typedef struct {
  char expression[INFIX_MAX_LEN];
  char tokens[INFIX_MAX_LEN][4];
  int token_count;
  int current_index;
  char op_stack[INFIX_MAX_LEN][4];
  int op_top;
  char postfix[INFIX_MAX_LEN * 2];
} InfixDS;

void infix_init(InfixDS *in);
void infix_snapshot(const InfixDS *in, StrBuf *out);
void infix_exec(InfixDS *in, const char *action, const char *payload_json, TraceCtx *tc);

/* Combined Session State for all 10 DSA modules */
typedef struct {
  QueueDS queue;
  CircularQueueDS circular_queue;
  PriorityQueueDS priority_queue;
  StackDS stack;
  LinkedListDS linked_list;
  DoublyLinkedListDS doubly_linked_list;
  ArrayDS array;
  GraphDS graph;
  BSTDS bst;
  InfixDS infix;
} DSASession;

void dsa_session_init(DSASession *sess);
void dsa_session_free(DSASession *sess);
void dsa_session_all_snapshots(const DSASession *sess, StrBuf *out);
void dsa_session_dispatch(DSASession *sess, const char *request_json, StrBuf *response_json);

#endif
