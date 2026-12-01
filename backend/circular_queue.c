#include "dsa.h"

#include <stdio.h>
#include <string.h>

void cqueue_init(CircularQueueDS *cq) {
  memset(cq->items, 0, sizeof(cq->items));
  memset(cq->occupied, 0, sizeof(cq->occupied));
  cq->front = -1;
  cq->rear = -1;
  cq->size = 0;
}

void cqueue_snapshot(const CircularQueueDS *cq, StrBuf *out) {
  sb_reset(out);
  sb_append_str(out, "{\"slots\":[");
  for (int i = 0; i < CQUEUE_CAP; ++i) {
    if (i > 0) sb_append_char(out, ',');
    if (cq->occupied[i]) {
      sb_appendf(out, "%d", cq->items[i]);
    } else {
      sb_append_str(out, "null");
    }
  }
  sb_appendf(out, "],\"front\":%d,\"rear\":%d,\"size\":%d,\"capacity\":%d}",
             cq->front, cq->rear, cq->size, CQUEUE_CAP);
}

static void emit_cq_frame(TraceCtx *tc, const CircularQueueDS *cq, const char *status,
                          const char *narration, const int *active, int act_n,
                          const char *extra_json) {
  StrBuf snap;
  sb_init(&snap);
  cqueue_snapshot(cq, &snap);
  trace_emit(tc, status, narration, snap.data, active, act_n, NULL, 0, extra_json);
  sb_free(&snap);
}

void cqueue_exec(CircularQueueDS *cq, const char *action, const char *payload_json, TraceCtx *tc) {
  char msg[224];

  if (strcmp(action, "snapshot") == 0) {
    emit_cq_frame(tc, cq, "done",
                  cq->size == 0 ? "Circular Queue is empty (size = 0, front = -1, rear = -1)."
                                : "Current Circular Queue ring state.",
                  NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "clear") == 0) {
    cqueue_init(cq);
    emit_cq_frame(tc, cq, "done",
                  "Cleared Circular Queue: reset front = -1, rear = -1, size = 0.",
                  NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "enqueue") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_cq_frame(tc, cq, "error", "Invalid input: enter an integer value to enqueue.",
                    NULL, 0, NULL);
      return;
    }
    if (cq->size >= CQUEUE_CAP) {
      snprintf(msg, sizeof(msg),
               "STACK OVERFLOW: Circular Queue full ((rear + 1) %% %d == front (%d)). Cannot enqueue %d.",
               CQUEUE_CAP, cq->front, val);
      emit_cq_frame(tc, cq, "error", msg, &cq->rear, 1, "\"stackEvent\":\"OVERFLOW\"");
      return;
    }

    int next_rear = (cq->size == 0) ? 0 : (cq->rear + 1) % CQUEUE_CAP;
    bool wrapped = (cq->size > 0 && next_rear == 0);

    if (cq->size == 0) {
      emit_cq_frame(tc, cq, "step",
                    "Ring is empty (front = -1, rear = -1). Setting front = 0 and rear = 0.",
                    NULL, 0, NULL);
      cq->front = 0;
      cq->rear = 0;
    } else {
      int prev_rear = cq->rear;
      snprintf(msg, sizeof(msg),
               wrapped
                   ? "Modulo wrap-around: rear = (%d + 1) %% %d = 0."
                   : "Advancing rear = (%d + 1) %% %d = %d.",
               prev_rear, CQUEUE_CAP, next_rear);
      emit_cq_frame(tc, cq, "step", msg, &prev_rear, 1, NULL);
      cq->rear = next_rear;
    }

    cq->items[cq->rear] = val;
    cq->occupied[cq->rear] = true;
    cq->size++;
    int r_idx = cq->rear;
    snprintf(msg, sizeof(msg),
             "Enqueued %d at slot[%d]. front = %d, rear = %d (size = %d / %d).",
             val, r_idx, cq->front, cq->rear, cq->size, CQUEUE_CAP);
    emit_cq_frame(tc, cq, "done", msg, &r_idx, 1, NULL);
    return;
  }

  if (strcmp(action, "dequeue") == 0) {
    if (cq->size == 0) {
      emit_cq_frame(tc, cq, "error",
                    "STACK UNDERFLOW: Circular Queue is empty (size = 0). Cannot dequeue.",
                    NULL, 0, "\"stackEvent\":\"UNDERFLOW\"");
      return;
    }

    int f_idx = cq->front;
    int removed = cq->items[f_idx];
    snprintf(msg, sizeof(msg),
             "Reading FRONT element %d at slot[%d] for dequeue.", removed, f_idx);
    emit_cq_frame(tc, cq, "step", msg, &f_idx, 1, NULL);

    cq->occupied[f_idx] = false;
    cq->items[f_idx] = 0;
    cq->size--;

    if (cq->size == 0) {
      cq->front = -1;
      cq->rear = -1;
      snprintf(msg, sizeof(msg),
               "Dequeued %d. Ring is now empty (front = -1, rear = -1).", removed);
      emit_cq_frame(tc, cq, "done", msg, NULL, 0, NULL);
    } else {
      bool wrapped = (f_idx + 1 == CQUEUE_CAP);
      cq->front = (f_idx + 1) % CQUEUE_CAP;
      int new_f = cq->front;
      if (wrapped) {
        snprintf(msg, sizeof(msg),
                 "Dequeued %d. FRONT wrapped around: (%d + 1) %% %d = %d.",
                 removed, f_idx, CQUEUE_CAP, new_f);
      } else {
        snprintf(msg, sizeof(msg),
                 "Dequeued %d. FRONT advanced to slot[%d] (size = %d / %d).",
                 removed, new_f, cq->size, CQUEUE_CAP);
      }
      emit_cq_frame(tc, cq, "done", msg, &new_f, 1, NULL);
    }
    return;
  }

  if (strcmp(action, "peek") == 0) {
    if (cq->size == 0) {
      emit_cq_frame(tc, cq, "error",
                    "STACK UNDERFLOW: Circular Queue is empty (front = -1). Nothing to peek.",
                    NULL, 0, "\"stackEvent\":\"UNDERFLOW\"");
      return;
    }
    int f_idx = cq->front;
    snprintf(msg, sizeof(msg),
             "Peek FRONT: slot[%d] = %d (REAR at slot[%d]).",
             f_idx, cq->items[f_idx], cq->rear);
    emit_cq_frame(tc, cq, "found", msg, &f_idx, 1, NULL);
    return;
  }

  emit_cq_frame(tc, cq, "error", "Unknown Circular Queue action.", NULL, 0, NULL);
}
