#include "dsa.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_empty_initial_states(void) {
  DSASession s;
  dsa_session_init(&s);

  assert(s.queue.size == 0 && s.queue.front == -1 && s.queue.rear == -1);
  assert(s.circular_queue.size == 0 && s.circular_queue.front == -1 && s.circular_queue.rear == -1);
  assert(s.priority_queue.size == 0);
  assert(s.stack.top == -1);
  assert(s.linked_list.head == NULL && s.linked_list.size == 0);
  assert(s.doubly_linked_list.head == NULL && s.doubly_linked_list.tail == NULL && s.doubly_linked_list.size == 0);
  assert(s.array.length == 0);
  assert(s.graph.num_vertices == 0 && s.graph.num_edges == 0);
  assert(s.bst.root == NULL && s.bst.size == 0);
  assert(s.infix.expression[0] == '\0' && s.infix.op_top == -1);

  dsa_session_free(&s);
}

static void test_operations_and_traces(void) {
  DSASession s;
  dsa_session_init(&s);
  StrBuf resp;
  sb_init(&resp);

  /* Queue capacity = 5 + Overflow & Underflow */
  dsa_session_dispatch(&s, "{\"module\":\"queue\",\"action\":\"dequeue\"}", &resp);
  assert(strstr(resp.data, "STACK UNDERFLOW") != NULL);
  assert(strstr(resp.data, "\"stackEvent\":\"UNDERFLOW\"") != NULL);
  for (int i = 1; i <= 5; ++i) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "{\"module\":\"queue\",\"action\":\"enqueue\",\"value\":%d}", i * 10);
    dsa_session_dispatch(&s, cmd, &resp);
  }
  assert(s.queue.size == 5);
  dsa_session_dispatch(&s, "{\"module\":\"queue\",\"action\":\"enqueue\",\"value\":60}", &resp);
  assert(strstr(resp.data, "STACK OVERFLOW") != NULL);
  assert(strstr(resp.data, "\"stackEvent\":\"OVERFLOW\"") != NULL);
  assert(s.queue.size == 5);

  /* Circular Queue capacity = 5 + wrap-around + Overflow & Underflow */
  dsa_session_dispatch(&s, "{\"module\":\"circular_queue\",\"action\":\"dequeue\"}", &resp);
  assert(strstr(resp.data, "STACK UNDERFLOW") != NULL);
  assert(strstr(resp.data, "\"stackEvent\":\"UNDERFLOW\"") != NULL);
  for (int i = 1; i <= 5; ++i) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "{\"module\":\"circular_queue\",\"action\":\"enqueue\",\"value\":%d}", i * 10);
    dsa_session_dispatch(&s, cmd, &resp);
  }
  assert(s.circular_queue.size == 5 && s.circular_queue.front == 0 && s.circular_queue.rear == 4);
  dsa_session_dispatch(&s, "{\"module\":\"circular_queue\",\"action\":\"dequeue\"}", &resp);
  assert(s.circular_queue.front == 1 && s.circular_queue.size == 4);
  dsa_session_dispatch(&s, "{\"module\":\"circular_queue\",\"action\":\"enqueue\",\"value\":60}", &resp);
  assert(s.circular_queue.rear == 0 && s.circular_queue.size == 5);
  dsa_session_dispatch(&s, "{\"module\":\"circular_queue\",\"action\":\"enqueue\",\"value\":70}", &resp);
  assert(strstr(resp.data, "STACK OVERFLOW") != NULL);
  assert(strstr(resp.data, "\"stackEvent\":\"OVERFLOW\"") != NULL);
  assert(s.circular_queue.size == 5);

  /* Priority Queue capacity = 5 + ordering + Overflow & Underflow */
  dsa_session_dispatch(&s, "{\"module\":\"priority_queue\",\"action\":\"dequeue\"}", &resp);
  assert(strstr(resp.data, "STACK UNDERFLOW") != NULL);
  assert(strstr(resp.data, "\"stackEvent\":\"UNDERFLOW\"") != NULL);
  dsa_session_dispatch(&s, "{\"module\":\"priority_queue\",\"action\":\"enqueue\",\"value\":100,\"priority\":3}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"priority_queue\",\"action\":\"enqueue\",\"value\":200,\"priority\":1}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"priority_queue\",\"action\":\"enqueue\",\"value\":300,\"priority\":2}", &resp);
  assert(s.priority_queue.items[0].value == 200);
  assert(s.priority_queue.items[1].value == 300);
  assert(s.priority_queue.items[2].value == 100);
  dsa_session_dispatch(&s, "{\"module\":\"priority_queue\",\"action\":\"enqueue\",\"value\":400,\"priority\":4}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"priority_queue\",\"action\":\"enqueue\",\"value\":500,\"priority\":5}", &resp);
  assert(s.priority_queue.size == 5);
  dsa_session_dispatch(&s, "{\"module\":\"priority_queue\",\"action\":\"enqueue\",\"value\":600,\"priority\":1}", &resp);
  assert(strstr(resp.data, "STACK OVERFLOW") != NULL);
  assert(strstr(resp.data, "\"stackEvent\":\"OVERFLOW\"") != NULL);
  assert(s.priority_queue.size == 5);

  /* Stack capacity = 5 + Overflow & Underflow */
  dsa_session_dispatch(&s, "{\"module\":\"stack\",\"action\":\"pop\"}", &resp);
  assert(strstr(resp.data, "STACK UNDERFLOW") != NULL);
  for (int i = 1; i <= 5; ++i) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "{\"module\":\"stack\",\"action\":\"push\",\"value\":%d}", i * 10);
    dsa_session_dispatch(&s, cmd, &resp);
  }
  assert(s.stack.top == 4);
  dsa_session_dispatch(&s, "{\"module\":\"stack\",\"action\":\"push\",\"value\":60}", &resp);
  assert(strstr(resp.data, "STACK OVERFLOW") != NULL);
  assert(s.stack.top == 4);

  /* Singly Linked List */
  dsa_session_dispatch(&s, "{\"module\":\"linked_list\",\"action\":\"insert_head\",\"value\":15}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"linked_list\",\"action\":\"insert_tail\",\"value\":30}", &resp);
  assert(s.linked_list.size == 2);

  /* Doubly Linked List */
  dsa_session_dispatch(&s, "{\"module\":\"doubly_linked_list\",\"action\":\"insert_head\",\"value\":10}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"doubly_linked_list\",\"action\":\"insert_tail\",\"value\":20}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"doubly_linked_list\",\"action\":\"insert_index\",\"index\":1,\"value\":15}", &resp);
  assert(s.doubly_linked_list.size == 3);
  assert(s.doubly_linked_list.head->value == 10);
  assert(s.doubly_linked_list.head->next->value == 15);
  assert(s.doubly_linked_list.tail->value == 20);
  assert(s.doubly_linked_list.tail->prev->value == 15);
  dsa_session_dispatch(&s, "{\"module\":\"doubly_linked_list\",\"action\":\"traverse_reverse\"}", &resp);
  assert(strstr(resp.data, "Reverse traversal") != NULL);

  /* Array capacity = 5 + Binary Search + Overflow & Underflow */
  dsa_session_dispatch(&s, "{\"module\":\"array\",\"action\":\"delete_index\",\"index\":0}", &resp);
  assert(strstr(resp.data, "STACK UNDERFLOW") != NULL);
  assert(strstr(resp.data, "\"stackEvent\":\"UNDERFLOW\"") != NULL);
  dsa_session_dispatch(&s, "{\"module\":\"array\",\"action\":\"insert_index\",\"index\":0,\"value\":5}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"array\",\"action\":\"insert_index\",\"index\":1,\"value\":12}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"array\",\"action\":\"binary_search\",\"value\":12}", &resp);
  assert(strstr(resp.data, "\"status\":\"found\"") != NULL);
  dsa_session_dispatch(&s, "{\"module\":\"array\",\"action\":\"insert_index\",\"index\":2,\"value\":20}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"array\",\"action\":\"insert_index\",\"index\":3,\"value\":30}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"array\",\"action\":\"insert_index\",\"index\":4,\"value\":40}", &resp);
  assert(s.array.length == 5);
  dsa_session_dispatch(&s, "{\"module\":\"array\",\"action\":\"insert_index\",\"index\":5,\"value\":50}", &resp);
  assert(strstr(resp.data, "STACK OVERFLOW") != NULL);
  assert(strstr(resp.data, "\"stackEvent\":\"OVERFLOW\"") != NULL);
  assert(s.array.length == 5);

  /* Graph BFS */
  dsa_session_dispatch(&s, "{\"module\":\"graph\",\"action\":\"add_vertex\",\"label\":\"A\"}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"graph\",\"action\":\"add_vertex\",\"label\":\"B\"}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"graph\",\"action\":\"add_edge\",\"from\":\"A\",\"to\":\"B\"}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"graph\",\"action\":\"bfs\",\"start\":\"A\"}", &resp);
  assert(strstr(resp.data, "\"BFS Complete!") != NULL);

  /* BST */
  dsa_session_dispatch(&s, "{\"module\":\"bst\",\"action\":\"insert\",\"value\":50}", &resp);
  dsa_session_dispatch(&s, "{\"module\":\"bst\",\"action\":\"insert\",\"value\":30}", &resp);
  assert(s.bst.size == 2);

  /* Infix to Postfix */
  dsa_session_dispatch(&s, "{\"module\":\"infix\",\"action\":\"convert\",\"expression\":\"(A+B)*C-D\"}", &resp);
  assert(strcmp(s.infix.postfix, "AB+C*D-") == 0);

  sb_free(&resp);
  dsa_session_free(&s);
}

int main(void) {
  test_empty_initial_states();
  test_operations_and_traces();
  printf("All pure C DSA backend tests passed (0 failures).\n");
  return 0;
}
