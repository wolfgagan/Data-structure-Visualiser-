#include "dsa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void dll_init(DoublyLinkedListDS *dll) {
  dll->head = NULL;
  dll->tail = NULL;
  dll->size = 0;
  dll->next_id = 1;
}

void dll_free(DoublyLinkedListDS *dll) {
  DListNode *curr = dll->head;
  while (curr) {
    DListNode *nxt = curr->next;
    free(curr);
    curr = nxt;
  }
  dll->head = NULL;
  dll->tail = NULL;
  dll->size = 0;
}

static void fmt_ptr(const void *ptr, char *buf, size_t cap) {
  if (ptr) {
    snprintf(buf, cap, "0x%llx", (unsigned long long)(uintptr_t)ptr);
  } else {
    snprintf(buf, cap, "NULL");
  }
}

void dll_snapshot(const DoublyLinkedListDS *dll, StrBuf *out) {
  sb_reset(out);
  char h_buf[32], t_buf[32];
  fmt_ptr(dll->head, h_buf, sizeof(h_buf));
  fmt_ptr(dll->tail, t_buf, sizeof(t_buf));

  sb_append_str(out, "{\"headAddr\":");
  sb_append_json_str(out, h_buf);
  sb_append_str(out, ",\"tailAddr\":");
  sb_append_json_str(out, t_buf);
  sb_appendf(out, ",\"size\":%d,\"nodes\":[", dll->size);

  const DListNode *curr = dll->head;
  int idx = 0;
  while (curr) {
    if (idx > 0) sb_append_char(out, ',');
    char a_buf[32], p_buf[32], n_buf[32];
    fmt_ptr(curr, a_buf, sizeof(a_buf));
    fmt_ptr(curr->prev, p_buf, sizeof(p_buf));
    fmt_ptr(curr->next, n_buf, sizeof(n_buf));

    sb_appendf(out, "{\"id\":%d,\"value\":%d,\"addr\":", curr->id, curr->value);
    sb_append_json_str(out, a_buf);
    sb_append_str(out, ",\"prevAddr\":");
    sb_append_json_str(out, p_buf);
    sb_append_str(out, ",\"nextAddr\":");
    sb_append_json_str(out, n_buf);
    sb_append_char(out, '}');
    curr = curr->next;
    idx++;
  }
  sb_append_str(out, "]}");
}

static void emit_dll_frame(TraceCtx *tc, const DoublyLinkedListDS *dll, const char *status,
                           const char *narration, const int *active, int act_n,
                           const int *sec, int sec_n) {
  StrBuf snap;
  sb_init(&snap);
  dll_snapshot(dll, &snap);
  trace_emit(tc, status, narration, snap.data, active, act_n, sec, sec_n, NULL);
  sb_free(&snap);
}

void dll_exec(DoublyLinkedListDS *dll, const char *action, const char *payload_json, TraceCtx *tc) {
  char msg[240];

  if (strcmp(action, "snapshot") == 0) {
    emit_dll_frame(tc, dll, "done",
                   dll->head == NULL ? "Doubly Linked List is empty (head = NULL, tail = NULL)."
                                     : "Current Doubly Linked List memory state.",
                   NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "clear") == 0) {
    dll_free(dll);
    dll->next_id = 1;
    emit_dll_frame(tc, dll, "done",
                   "Freed all DListNode allocations; reset head = NULL, tail = NULL.",
                   NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "insert_head") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_dll_frame(tc, dll, "error", "Invalid input: enter an integer value.",
                     NULL, 0, NULL, 0);
      return;
    }
    if (dll->size >= 12) {
      emit_dll_frame(tc, dll, "error", "Doubly Linked List limit (12 nodes) reached.",
                     NULL, 0, NULL, 0);
      return;
    }
    DListNode *node = (DListNode *)malloc(sizeof(DListNode));
    if (!node) {
      emit_dll_frame(tc, dll, "error", "Memory allocation failed.", NULL, 0, NULL, 0);
      return;
    }
    node->id = dll->next_id++;
    node->value = val;
    node->prev = NULL;
    node->next = dll->head;

    if (dll->head) {
      int old_head_id = dll->head->id;
      snprintf(msg, sizeof(msg),
               "Allocated %d (%p). Wiring new->next = old head (%d) and old_head->prev = new.",
               val, (void *)node, dll->head->value);
      emit_dll_frame(tc, dll, "step", msg, NULL, 0, &old_head_id, 1);
      dll->head->prev = node;
    } else {
      dll->tail = node;
    }
    dll->head = node;
    dll->size++;
    int nid = node->id;
    snprintf(msg, sizeof(msg), "Inserted %d at HEAD (%p). size = %d.", val, (void *)node, dll->size);
    emit_dll_frame(tc, dll, "done", msg, &nid, 1, NULL, 0);
    return;
  }

  if (strcmp(action, "insert_tail") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_dll_frame(tc, dll, "error", "Invalid input: enter an integer value.",
                     NULL, 0, NULL, 0);
      return;
    }
    if (dll->size >= 12) {
      emit_dll_frame(tc, dll, "error", "Doubly Linked List limit (12 nodes) reached.",
                     NULL, 0, NULL, 0);
      return;
    }
    DListNode *node = (DListNode *)malloc(sizeof(DListNode));
    if (!node) {
      emit_dll_frame(tc, dll, "error", "Memory allocation failed.", NULL, 0, NULL, 0);
      return;
    }
    node->id = dll->next_id++;
    node->value = val;
    node->next = NULL;
    node->prev = dll->tail;

    if (dll->tail) {
      int old_tail_id = dll->tail->id;
      snprintf(msg, sizeof(msg),
               "O(1) TAIL access at %d (%p). Wiring tail->next = new and new->prev = tail.",
               dll->tail->value, (void *)dll->tail);
      emit_dll_frame(tc, dll, "step", msg, &old_tail_id, 1, NULL, 0);
      dll->tail->next = node;
    } else {
      dll->head = node;
    }
    dll->tail = node;
    dll->size++;
    int nid = node->id;
    snprintf(msg, sizeof(msg), "Inserted %d at TAIL (%p). size = %d.", val, (void *)node, dll->size);
    emit_dll_frame(tc, dll, "done", msg, &nid, 1, NULL, 0);
    return;
  }

  if (strcmp(action, "insert_index") == 0) {
    int val = 0, idx = 0;
    if (!json_get_int(payload_json, "value", &val) ||
        !json_get_int(payload_json, "index", &idx)) {
      emit_dll_frame(tc, dll, "error", "Invalid input: provide integer value and index.",
                     NULL, 0, NULL, 0);
      return;
    }
    if (idx < 0 || idx > dll->size) {
      snprintf(msg, sizeof(msg), "Index %d out of bounds (valid: 0 to %d).", idx, dll->size);
      emit_dll_frame(tc, dll, "error", msg, NULL, 0, NULL, 0);
      return;
    }
    if (dll->size >= 12) {
      emit_dll_frame(tc, dll, "error", "Doubly Linked List limit (12 nodes) reached.",
                     NULL, 0, NULL, 0);
      return;
    }

    DListNode *node = (DListNode *)malloc(sizeof(DListNode));
    if (!node) {
      emit_dll_frame(tc, dll, "error", "Memory allocation failed.", NULL, 0, NULL, 0);
      return;
    }
    node->id = dll->next_id++;
    node->value = val;

    if (idx == 0) {
      node->prev = NULL;
      node->next = dll->head;
      if (dll->head) dll->head->prev = node;
      else dll->tail = node;
      dll->head = node;
      dll->size++;
      int nid = node->id;
      snprintf(msg, sizeof(msg), "Inserted %d at index 0 (new HEAD).", val);
      emit_dll_frame(tc, dll, "done", msg, &nid, 1, NULL, 0);
      return;
    }

    if (idx == dll->size) {
      node->next = NULL;
      node->prev = dll->tail;
      if (dll->tail) dll->tail->next = node;
      else dll->head = node;
      dll->tail = node;
      dll->size++;
      int nid = node->id;
      snprintf(msg, sizeof(msg), "Inserted %d at index %d (new TAIL).", val, idx);
      emit_dll_frame(tc, dll, "done", msg, &nid, 1, NULL, 0);
      return;
    }

    DListNode *curr = dll->head;
    for (int i = 0; i < idx - 1; ++i) {
      int cid = curr->id;
      snprintf(msg, sizeof(msg), "Traversing forward: index %d (value %d).", i, curr->value);
      emit_dll_frame(tc, dll, "step", msg, &cid, 1, NULL, 0);
      curr = curr->next;
    }
    DListNode *after = curr->next;
    int pair[2] = {curr->id, after->id};
    snprintf(msg, sizeof(msg),
             "Rewiring bidirectional links between %d and %d to insert %d.",
             curr->value, after->value, val);
    emit_dll_frame(tc, dll, "step", msg, pair, 2, NULL, 0);

    node->prev = curr;
    node->next = after;
    curr->next = node;
    after->prev = node;
    dll->size++;
    int nid = node->id;
    snprintf(msg, sizeof(msg), "Inserted %d at index %d (size = %d).", val, idx, dll->size);
    emit_dll_frame(tc, dll, "done", msg, &nid, 1, NULL, 0);
    return;
  }

  if (strcmp(action, "delete_value") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_dll_frame(tc, dll, "error", "Invalid input: enter an integer value to delete.",
                     NULL, 0, NULL, 0);
      return;
    }
    if (!dll->head) {
      emit_dll_frame(tc, dll, "error", "Cannot delete: Doubly Linked List is empty.",
                     NULL, 0, NULL, 0);
      return;
    }

    DListNode *curr = dll->head;
    int pos = 0;
    while (curr) {
      int cid = curr->id;
      if (curr->value == val) {
        snprintf(msg, sizeof(msg),
                 "Match %d at index %d (%p). Updating neighbor prev/next pointers and freeing.",
                 val, pos, (void *)curr);
        emit_dll_frame(tc, dll, "step", msg, &cid, 1, NULL, 0);

        if (curr->prev) curr->prev->next = curr->next;
        else dll->head = curr->next;

        if (curr->next) curr->next->prev = curr->prev;
        else dll->tail = curr->prev;

        free(curr);
        dll->size--;
        snprintf(msg, sizeof(msg), "Deleted %d from Doubly Linked List (size = %d).", val, dll->size);
        emit_dll_frame(tc, dll, "done", msg, NULL, 0, NULL, 0);
        return;
      }
      snprintf(msg, sizeof(msg), "Visiting index %d: %d != %d. Following next pointer.",
               pos, curr->value, val);
      emit_dll_frame(tc, dll, "step", msg, &cid, 1, NULL, 0);
      curr = curr->next;
      pos++;
    }
    snprintf(msg, sizeof(msg), "Value %d not found in Doubly Linked List.", val);
    emit_dll_frame(tc, dll, "not_found", msg, NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "search") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_dll_frame(tc, dll, "error", "Invalid input: enter an integer value to search.",
                     NULL, 0, NULL, 0);
      return;
    }
    if (!dll->head) {
      emit_dll_frame(tc, dll, "not_found", "Search aborted: Doubly Linked List is empty.",
                     NULL, 0, NULL, 0);
      return;
    }
    DListNode *curr = dll->head;
    int pos = 0;
    while (curr) {
      int cid = curr->id;
      if (curr->value == val) {
        snprintf(msg, sizeof(msg), "Found %d at index %d (%p)!", val, pos, (void *)curr);
        emit_dll_frame(tc, dll, "found", msg, &cid, 1, NULL, 0);
        return;
      }
      snprintf(msg, sizeof(msg), "Forward scan [%d]: %d != %d.", pos, curr->value, val);
      emit_dll_frame(tc, dll, "step", msg, &cid, 1, NULL, 0);
      curr = curr->next;
      pos++;
    }
    snprintf(msg, sizeof(msg), "Reached NULL: value %d not found.", val);
    emit_dll_frame(tc, dll, "not_found", msg, NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "traverse_reverse") == 0) {
    if (!dll->tail) {
      emit_dll_frame(tc, dll, "error", "Cannot traverse reverse: Doubly Linked List is empty.",
                     NULL, 0, NULL, 0);
      return;
    }
    DListNode *curr = dll->tail;
    int pos = dll->size - 1;
    while (curr) {
      int cid = curr->id;
      snprintf(msg, sizeof(msg),
               "Reverse traversal via prev pointer: index %d, value %d (%p).",
               pos, curr->value, (void *)curr);
      emit_dll_frame(tc, dll, curr->prev ? "step" : "done", msg, &cid, 1, NULL, 0);
      curr = curr->prev;
      pos--;
    }
    return;
  }

  emit_dll_frame(tc, dll, "error", "Unknown Doubly Linked List action.", NULL, 0, NULL, 0);
}
