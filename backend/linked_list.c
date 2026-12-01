#include "dsa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void ll_init(LinkedListDS *ll) {
  ll->head = NULL;
  ll->size = 0;
  ll->next_id = 1;
}

void ll_free(LinkedListDS *ll) {
  ListNode *curr = ll->head;
  while (curr) {
    ListNode *nxt = curr->next;
    free(curr);
    curr = nxt;
  }
  ll->head = NULL;
  ll->size = 0;
}

void ll_snapshot(const LinkedListDS *ll, StrBuf *out) {
  sb_reset(out);
  sb_append_str(out, "{\"headAddr\":");
  if (ll->head) {
    char addr_buf[32];
    snprintf(addr_buf, sizeof(addr_buf), "0x%llx", (unsigned long long)(uintptr_t)ll->head);
    sb_append_json_str(out, addr_buf);
  } else {
    sb_append_json_str(out, "NULL");
  }
  sb_appendf(out, ",\"size\":%d,\"nodes\":[", ll->size);
  const ListNode *curr = ll->head;
  int idx = 0;
  while (curr) {
    if (idx > 0) {
      sb_append_char(out, ',');
    }
    char addr_buf[32];
    char next_buf[32];
    snprintf(addr_buf, sizeof(addr_buf), "0x%llx", (unsigned long long)(uintptr_t)curr);
    if (curr->next) {
      snprintf(next_buf, sizeof(next_buf), "0x%llx", (unsigned long long)(uintptr_t)curr->next);
    } else {
      snprintf(next_buf, sizeof(next_buf), "NULL");
    }
    sb_appendf(out, "{\"id\":%d,\"value\":%d,\"addr\":", curr->id, curr->value);
    sb_append_json_str(out, addr_buf);
    sb_append_str(out, ",\"nextAddr\":");
    sb_append_json_str(out, next_buf);
    sb_append_char(out, '}');
    curr = curr->next;
    idx++;
  }
  sb_append_str(out, "]}");
}

static void emit_ll_frame(TraceCtx *tc, const LinkedListDS *ll, const char *status,
                          const char *narration, const int *active, int act_n,
                          const int *sec, int sec_n) {
  StrBuf snap;
  sb_init(&snap);
  ll_snapshot(ll, &snap);
  trace_emit(tc, status, narration, snap.data, active, act_n, sec, sec_n, NULL);
  sb_free(&snap);
}

void ll_exec(LinkedListDS *ll, const char *action, const char *payload_json, TraceCtx *tc) {
  char msg[224];

  if (strcmp(action, "snapshot") == 0) {
    emit_ll_frame(tc, ll, "done",
                  ll->head == NULL ? "Linked List is empty (head = NULL)." : "Current Linked List memory state.",
                  NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "clear") == 0) {
    ll_free(ll);
    ll->next_id = 1;
    emit_ll_frame(tc, ll, "done", "Freed all ListNode allocations; reset head = NULL.",
                  NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "insert_head") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_ll_frame(tc, ll, "error", "Invalid input: enter an integer value.", NULL, 0, NULL, 0);
      return;
    }
    if (ll->size >= 16) {
      emit_ll_frame(tc, ll, "error", "List limit (16 nodes) reached for visualization.", NULL, 0, NULL, 0);
      return;
    }
    ListNode *node = (ListNode *)malloc(sizeof(ListNode));
    if (!node) {
      emit_ll_frame(tc, ll, "error", "Memory allocation failed.", NULL, 0, NULL, 0);
      return;
    }
    node->id = ll->next_id++;
    node->value = val;
    node->next = ll->head;

    if (ll->head) {
      int prev_head = ll->head->id;
      snprintf(msg, sizeof(msg),
               "Allocated node %d (%p). Setting newNode->next = current head (%d).",
               val, (void *)node, ll->head->value);
      emit_ll_frame(tc, ll, "step", msg, NULL, 0, &prev_head, 1);
    }

    ll->head = node;
    ll->size++;
    int nid = node->id;
    snprintf(msg, sizeof(msg),
             "Inserted %d at HEAD (%p). List size is now %d.",
             val, (void *)node, ll->size);
    emit_ll_frame(tc, ll, "done", msg, &nid, 1, NULL, 0);
    return;
  }

  if (strcmp(action, "insert_tail") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_ll_frame(tc, ll, "error", "Invalid input: enter an integer value.", NULL, 0, NULL, 0);
      return;
    }
    if (ll->size >= 16) {
      emit_ll_frame(tc, ll, "error", "List limit (16 nodes) reached for visualization.", NULL, 0, NULL, 0);
      return;
    }
    ListNode *node = (ListNode *)malloc(sizeof(ListNode));
    if (!node) {
      emit_ll_frame(tc, ll, "error", "Memory allocation failed.", NULL, 0, NULL, 0);
      return;
    }
    node->id = ll->next_id++;
    node->value = val;
    node->next = NULL;

    if (!ll->head) {
      ll->head = node;
      ll->size++;
      int nid = node->id;
      snprintf(msg, sizeof(msg),
               "List was empty (head = NULL). Allocated %d (%p) as HEAD.",
               val, (void *)node);
      emit_ll_frame(tc, ll, "done", msg, &nid, 1, NULL, 0);
      return;
    }

    ListNode *curr = ll->head;
    int pos = 0;
    while (curr->next) {
      int cid = curr->id;
      snprintf(msg, sizeof(msg),
               "Traversing to TAIL: at index %d (value %d, addr %p).",
               pos, curr->value, (void *)curr);
      emit_ll_frame(tc, ll, "step", msg, &cid, 1, NULL, 0);
      curr = curr->next;
      pos++;
    }
    int tail_id = curr->id;
    snprintf(msg, sizeof(msg),
             "Reached TAIL node (value %d). Linking tail->next = %p (%d).",
             curr->value, (void *)node, val);
    emit_ll_frame(tc, ll, "step", msg, &tail_id, 1, NULL, 0);

    curr->next = node;
    ll->size++;
    int nid = node->id;
    snprintf(msg, sizeof(msg), "Inserted %d at TAIL (size = %d).", val, ll->size);
    emit_ll_frame(tc, ll, "done", msg, &nid, 1, NULL, 0);
    return;
  }

  if (strcmp(action, "insert_index") == 0) {
    int val = 0;
    int idx = 0;
    if (!json_get_int(payload_json, "value", &val) ||
        !json_get_int(payload_json, "index", &idx)) {
      emit_ll_frame(tc, ll, "error", "Invalid input: enter both value and index.", NULL, 0, NULL, 0);
      return;
    }
    if (idx < 0 || idx > ll->size) {
      snprintf(msg, sizeof(msg), "Index %d out of bounds (valid range: 0 to %d).", idx, ll->size);
      emit_ll_frame(tc, ll, "error", msg, NULL, 0, NULL, 0);
      return;
    }
    if (ll->size >= 16) {
      emit_ll_frame(tc, ll, "error", "List limit (16 nodes) reached for visualization.", NULL, 0, NULL, 0);
      return;
    }

    ListNode *node = (ListNode *)malloc(sizeof(ListNode));
    if (!node) {
      emit_ll_frame(tc, ll, "error", "Memory allocation failed.", NULL, 0, NULL, 0);
      return;
    }
    node->id = ll->next_id++;
    node->value = val;

    if (idx == 0) {
      node->next = ll->head;
      ll->head = node;
      ll->size++;
      int nid = node->id;
      snprintf(msg, sizeof(msg), "Inserted %d at index 0 (new HEAD).", val);
      emit_ll_frame(tc, ll, "done", msg, &nid, 1, NULL, 0);
      return;
    }

    ListNode *curr = ll->head;
    for (int i = 0; i < idx - 1; ++i) {
      int cid = curr->id;
      snprintf(msg, sizeof(msg),
               "Traversing to predecessor at index %d (current node %d = %d).",
               idx - 1, i, curr->value);
      emit_ll_frame(tc, ll, "step", msg, &cid, 1, NULL, 0);
      curr = curr->next;
    }
    int pred_id = curr->id;
    snprintf(msg, sizeof(msg),
             "Found predecessor %d at index %d. Rewiring pointers to insert %d.",
             curr->value, idx - 1, val);
    emit_ll_frame(tc, ll, "step", msg, &pred_id, 1, NULL, 0);

    node->next = curr->next;
    curr->next = node;
    ll->size++;
    int nid = node->id;
    snprintf(msg, sizeof(msg), "Inserted %d at index %d (size = %d).", val, idx, ll->size);
    emit_ll_frame(tc, ll, "done", msg, &nid, 1, NULL, 0);
    return;
  }

  if (strcmp(action, "delete_value") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_ll_frame(tc, ll, "error", "Invalid input: enter an integer value to delete.", NULL, 0, NULL, 0);
      return;
    }
    if (!ll->head) {
      emit_ll_frame(tc, ll, "error", "Cannot delete: Linked List is empty (head = NULL).", NULL, 0, NULL, 0);
      return;
    }

    ListNode *curr = ll->head;
    ListNode *prev = NULL;
    int pos = 0;
    while (curr) {
      int cid = curr->id;
      if (curr->value == val) {
        snprintf(msg, sizeof(msg),
                 "Match found at index %d (value %d, addr %p). Unlinking and calling free().",
                 pos, val, (void *)curr);
        emit_ll_frame(tc, ll, "step", msg, &cid, 1, NULL, 0);

        if (prev) {
          prev->next = curr->next;
        } else {
          ll->head = curr->next;
        }
        free(curr);
        ll->size--;
        snprintf(msg, sizeof(msg), "Deleted %d from Linked List (size = %d).", val, ll->size);
        emit_ll_frame(tc, ll, "done", msg, NULL, 0, NULL, 0);
        return;
      }
      snprintf(msg, sizeof(msg),
               "Checking index %d: %d != %d. Advancing curr = curr->next.",
               pos, curr->value, val);
      emit_ll_frame(tc, ll, "step", msg, &cid, 1, NULL, 0);
      prev = curr;
      curr = curr->next;
      pos++;
    }

    snprintf(msg, sizeof(msg), "Value %d not found in Linked List.", val);
    emit_ll_frame(tc, ll, "not_found", msg, NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "search") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_ll_frame(tc, ll, "error", "Invalid input: enter an integer value to search.", NULL, 0, NULL, 0);
      return;
    }
    if (!ll->head) {
      emit_ll_frame(tc, ll, "not_found", "Search aborted: Linked List is empty (head = NULL).",
                    NULL, 0, NULL, 0);
      return;
    }

    ListNode *curr = ll->head;
    int pos = 0;
    while (curr) {
      int cid = curr->id;
      if (curr->value == val) {
        snprintf(msg, sizeof(msg),
                 "Found %d at index %d (memory address %p)!", val, pos, (void *)curr);
        emit_ll_frame(tc, ll, "found", msg, &cid, 1, NULL, 0);
        return;
      }
      snprintf(msg, sizeof(msg),
               "Visiting index %d: value %d != %d. Following next pointer.",
               pos, curr->value, val);
      emit_ll_frame(tc, ll, "step", msg, &cid, 1, NULL, 0);
      curr = curr->next;
      pos++;
    }
    snprintf(msg, sizeof(msg), "Reached NULL: value %d is not in the Linked List.", val);
    emit_ll_frame(tc, ll, "not_found", msg, NULL, 0, NULL, 0);
    return;
  }

  emit_ll_frame(tc, ll, "error", "Unknown Linked List action.", NULL, 0, NULL, 0);
}
