#include "dsa.h"

#include <stdio.h>
#include <string.h>

void queue_init(QueueDS *q) {
  memset(q->items, 0, sizeof(q->items));
  q->front = -1;
  q->rear = -1;
  q->size = 0;
}

void queue_snapshot(const QueueDS *q, StrBuf *out) {
  sb_reset(out);
  sb_append_str(out, "{\"items\":");
  sb_append_int_array(out, q->items, q->size);
  sb_appendf(out, ",\"front\":%d,\"rear\":%d,\"size\":%d,\"capacity\":%d}",
             q->front, q->rear, q->size, QUEUE_CAP);
}

static void emit_q_frame(TraceCtx *tc, const QueueDS *q, const char *status,
                         const char *narration, const int *active, int act_n,
                         const int *sec, int sec_n, const char *extra_json) {
  StrBuf snap;
  sb_init(&snap);
  queue_snapshot(q, &snap);
  trace_emit(tc, status, narration, snap.data, active, act_n, sec, sec_n, extra_json);
  sb_free(&snap);
}

void queue_exec(QueueDS *q, const char *action, const char *payload_json, TraceCtx *tc) {
  char msg[192];

  if (strcmp(action, "snapshot") == 0) {
    emit_q_frame(tc, q, "done",
                 q->size == 0 ? "Queue is empty (size = 0)." : "Current Queue memory state.",
                 NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "clear") == 0) {
    queue_init(q);
    emit_q_frame(tc, q, "done", "Cleared Queue: reset size = 0, FRONT = -1, REAR = -1.",
                 NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "enqueue") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_q_frame(tc, q, "error", "Invalid input: enter an integer value to enqueue.",
                   NULL, 0, NULL, 0, NULL);
      return;
    }
    if (q->size >= QUEUE_CAP) {
      snprintf(msg, sizeof(msg),
               "STACK OVERFLOW: Queue capacity (%d) reached. Cannot enqueue %d.",
               QUEUE_CAP, val);
      emit_q_frame(tc, q, "error", msg, NULL, 0, NULL, 0, "\"stackEvent\":\"OVERFLOW\"");
      return;
    }

    int prev_rear = q->rear;
    if (prev_rear >= 0) {
      snprintf(msg, sizeof(msg),
               "Checking REAR pointer at index %d before inserting %d.", prev_rear, val);
      emit_q_frame(tc, q, "step", msg, &prev_rear, 1, NULL, 0, NULL);
    } else {
      emit_q_frame(tc, q, "step",
                   "Queue is currently empty (FRONT = -1, REAR = -1). Initializing FRONT = 0.",
                   NULL, 0, NULL, 0, NULL);
    }

    if (q->size == 0) {
      q->front = 0;
    }
    q->rear = q->size;
    q->items[q->size] = val;
    q->size++;

    int new_idx = q->rear;
    snprintf(msg, sizeof(msg),
             "Enqueued %d at index %d. Updated REAR -> %d (size = %d).",
             val, new_idx, q->rear, q->size);
    emit_q_frame(tc, q, "done", msg, &new_idx, 1, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "dequeue") == 0) {
    if (q->size == 0) {
      emit_q_frame(tc, q, "error",
                   "STACK UNDERFLOW: Queue is empty (size = 0). Cannot dequeue.",
                   NULL, 0, NULL, 0, "\"stackEvent\":\"UNDERFLOW\"");
      return;
    }

    int front_idx = 0;
    int removed = q->items[0];
    snprintf(msg, sizeof(msg),
             "Accessing FRONT element %d at index 0 for dequeue.", removed);
    emit_q_frame(tc, q, "step", msg, &front_idx, 1, NULL, 0, NULL);

    for (int i = 0; i < q->size - 1; ++i) {
      q->items[i] = q->items[i + 1];
    }
    q->size--;
    if (q->size == 0) {
      q->front = -1;
      q->rear = -1;
      snprintf(msg, sizeof(msg),
               "Dequeued %d. Queue is now empty (FRONT = -1, REAR = -1, size = 0).",
               removed);
      emit_q_frame(tc, q, "done", msg, NULL, 0, NULL, 0, NULL);
    } else {
      q->front = 0;
      q->rear = q->size - 1;
      int new_front = 0;
      snprintf(msg, sizeof(msg),
               "Dequeued %d. Shifted remaining elements; FRONT -> %d, REAR -> %d (size = %d).",
               removed, q->items[0], q->rear, q->size);
      emit_q_frame(tc, q, "done", msg, &new_front, 1, NULL, 0, NULL);
    }
    return;
  }

  if (strcmp(action, "peek") == 0) {
    if (q->size == 0) {
      emit_q_frame(tc, q, "error",
                   "STACK UNDERFLOW: Queue is empty (FRONT = -1). Nothing to peek.",
                   NULL, 0, NULL, 0, "\"stackEvent\":\"UNDERFLOW\"");
      return;
    }
    int front_idx = 0;
    snprintf(msg, sizeof(msg),
             "Peek FRONT: value at index 0 is %d (REAR at index %d).",
             q->items[0], q->rear);
    emit_q_frame(tc, q, "found", msg, &front_idx, 1, NULL, 0, NULL);
    return;
  }

  emit_q_frame(tc, q, "error", "Unknown Queue action.", NULL, 0, NULL, 0, NULL);
}
