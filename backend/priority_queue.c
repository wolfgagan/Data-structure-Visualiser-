#include "dsa.h"

#include <stdio.h>
#include <string.h>

void pqueue_init(PriorityQueueDS *pq) {
  memset(pq->items, 0, sizeof(pq->items));
  pq->size = 0;
}

void pqueue_snapshot(const PriorityQueueDS *pq, StrBuf *out) {
  sb_reset(out);
  sb_appendf(out, "{\"size\":%d,\"capacity\":%d,\"items\":[", pq->size, PQUEUE_CAP);
  for (int i = 0; i < pq->size; ++i) {
    if (i > 0) sb_append_char(out, ',');
    sb_appendf(out, "{\"value\":%d,\"priority\":%d}",
               pq->items[i].value, pq->items[i].priority);
  }
  sb_append_str(out, "]}");
}

static void emit_pq_frame(TraceCtx *tc, const PriorityQueueDS *pq, const char *status,
                          const char *narration, const int *active, int act_n,
                          const int *sec, int sec_n, const char *extra_json) {
  StrBuf snap;
  sb_init(&snap);
  pqueue_snapshot(pq, &snap);
  trace_emit(tc, status, narration, snap.data, active, act_n, sec, sec_n, extra_json);
  sb_free(&snap);
}

void pqueue_exec(PriorityQueueDS *pq, const char *action, const char *payload_json, TraceCtx *tc) {
  char msg[224];

  if (strcmp(action, "snapshot") == 0) {
    emit_pq_frame(tc, pq, "done",
                  pq->size == 0 ? "Priority Queue is empty (size = 0)."
                                : "Current Priority Queue state.",
                  NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "clear") == 0) {
    pqueue_init(pq);
    emit_pq_frame(tc, pq, "done", "Cleared Priority Queue: reset size = 0.",
                  NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "enqueue") == 0) {
    int val = 0;
    int prio = 0;
    if (!json_get_int(payload_json, "value", &val) ||
        !json_get_int(payload_json, "priority", &prio)) {
      emit_pq_frame(tc, pq, "error",
                    "Invalid input: provide both integer value and priority (lower = higher urgency).",
                    NULL, 0, NULL, 0, NULL);
      return;
    }
    if (pq->size >= PQUEUE_CAP) {
      snprintf(msg, sizeof(msg),
               "STACK OVERFLOW: Priority Queue capacity (%d) reached. Cannot enqueue (%d, P=%d).",
               PQUEUE_CAP, val, prio);
      emit_pq_frame(tc, pq, "error", msg, NULL, 0, NULL, 0, "\"stackEvent\":\"OVERFLOW\"");
      return;
    }

    if (pq->size == 0) {
      pq->items[0].value = val;
      pq->items[0].priority = prio;
      pq->size = 1;
      int idx0 = 0;
      snprintf(msg, sizeof(msg),
               "Queue was empty. Inserted (%d, P=%d) at index 0.", val, prio);
      emit_pq_frame(tc, pq, "done", msg, &idx0, 1, NULL, 0, NULL);
      return;
    }

    int i = pq->size - 1;
    snprintf(msg, sizeof(msg),
             "Scanning from rear (index %d) to place (%d, P=%d) by priority.",
             i, val, prio);
    emit_pq_frame(tc, pq, "step", msg, &i, 1, NULL, 0, NULL);

    while (i >= 0 && pq->items[i].priority > prio) {
      pq->items[i + 1] = pq->items[i];
      int shifted_idx = i + 1;
      int old_idx = i;
      pq->size++;
      snprintf(msg, sizeof(msg),
               "Priority %d < item[%d] priority %d -> shifted (%d, P=%d) right to index %d.",
               prio, i, pq->items[i].priority, pq->items[i].value, pq->items[i].priority, shifted_idx);
      emit_pq_frame(tc, pq, "step", msg, &shifted_idx, 1, &old_idx, 1, NULL);
      pq->size--;
      i--;
    }

    int insert_pos = i + 1;
    pq->items[insert_pos].value = val;
    pq->items[insert_pos].priority = prio;
    pq->size++;
    snprintf(msg, sizeof(msg),
             "Inserted (%d, P=%d) at index %d (size = %d).",
             val, prio, insert_pos, pq->size);
    emit_pq_frame(tc, pq, "done", msg, &insert_pos, 1, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "dequeue") == 0) {
    if (pq->size == 0) {
      emit_pq_frame(tc, pq, "error",
                    "STACK UNDERFLOW: Priority Queue is empty (size = 0). Cannot dequeue.",
                    NULL, 0, NULL, 0, "\"stackEvent\":\"UNDERFLOW\"");
      return;
    }

    int idx0 = 0;
    PQItem front = pq->items[0];
    snprintf(msg, sizeof(msg),
             "Selecting highest-priority front item (%d, P=%d) at index 0.",
             front.value, front.priority);
    emit_pq_frame(tc, pq, "step", msg, &idx0, 1, NULL, 0, NULL);

    for (int i = 0; i < pq->size - 1; ++i) {
      pq->items[i] = pq->items[i + 1];
    }
    pq->size--;

    if (pq->size == 0) {
      snprintf(msg, sizeof(msg),
               "Dequeued (%d, P=%d). Priority Queue is now empty.", front.value, front.priority);
      emit_pq_frame(tc, pq, "done", msg, NULL, 0, NULL, 0, NULL);
    } else {
      snprintf(msg, sizeof(msg),
               "Dequeued (%d, P=%d). New highest-priority front is (%d, P=%d).",
               front.value, front.priority, pq->items[0].value, pq->items[0].priority);
      emit_pq_frame(tc, pq, "done", msg, &idx0, 1, NULL, 0, NULL);
    }
    return;
  }

  if (strcmp(action, "peek") == 0) {
    if (pq->size == 0) {
      emit_pq_frame(tc, pq, "error",
                    "STACK UNDERFLOW: Priority Queue is empty (size = 0). Nothing to peek.",
                    NULL, 0, NULL, 0, "\"stackEvent\":\"UNDERFLOW\"");
      return;
    }
    int idx0 = 0;
    snprintf(msg, sizeof(msg),
             "Peek Highest Priority: value %d with priority P=%d at index 0.",
             pq->items[0].value, pq->items[0].priority);
    emit_pq_frame(tc, pq, "found", msg, &idx0, 1, NULL, 0, NULL);
    return;
  }

  emit_pq_frame(tc, pq, "error", "Unknown Priority Queue action.", NULL, 0, NULL, 0, NULL);
}
