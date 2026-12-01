#include "dsa.h"

#include <stdio.h>
#include <string.h>

void stack_init(StackDS *s) {
  memset(s->items, 0, sizeof(s->items));
  s->top = -1;
}

void stack_snapshot(const StackDS *s, StrBuf *out) {
  sb_reset(out);
  int count = s->top + 1;
  sb_append_str(out, "{\"items\":");
  sb_append_int_array(out, s->items, count);
  sb_appendf(out, ",\"top\":%d,\"size\":%d,\"capacity\":%d}",
             s->top, count, STACK_CAP);
}

static void emit_s_frame(TraceCtx *tc, const StackDS *s, const char *status,
                         const char *narration, const int *active, int act_n,
                         const char *extra_json) {
  StrBuf snap;
  sb_init(&snap);
  stack_snapshot(s, &snap);
  trace_emit(tc, status, narration, snap.data, active, act_n, NULL, 0, extra_json);
  sb_free(&snap);
}

void stack_exec(StackDS *s, const char *action, const char *payload_json, TraceCtx *tc) {
  char msg[224];

  if (strcmp(action, "snapshot") == 0) {
    emit_s_frame(tc, s, "done",
                 s->top == -1 ? "Stack is empty (top = -1, capacity = 5)." : "Current Stack memory state.",
                 NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "clear") == 0) {
    stack_init(s);
    emit_s_frame(tc, s, "done", "Cleared Stack: reset top = -1 (0 / 5 slots used).",
                 NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "push") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_s_frame(tc, s, "error", "Invalid input: enter an integer value to push.",
                   NULL, 0, NULL);
      return;
    }
    if (s->top >= STACK_CAP - 1) {
      int top_idx = s->top;
      snprintf(msg, sizeof(msg),
               "STACK OVERFLOW: top == %d (capacity %d reached). Cannot push %d.",
               s->top, STACK_CAP, val);
      emit_s_frame(tc, s, "error", msg, &top_idx, 1, "\"stackEvent\":\"OVERFLOW\"");
      return;
    }

    if (s->top >= 0) {
      int cur = s->top;
      snprintf(msg, sizeof(msg),
               "Current TOP is at index %d (value %d). Incrementing TOP to %d.",
               s->top, s->items[s->top], s->top + 1);
      emit_s_frame(tc, s, "step", msg, &cur, 1, NULL);
    } else {
      emit_s_frame(tc, s, "step",
                   "Stack is empty (top = -1). Incrementing TOP to 0.", NULL, 0, NULL);
    }

    s->top++;
    s->items[s->top] = val;
    int new_top = s->top;
    snprintf(msg, sizeof(msg), "Pushed %d onto Stack at index %d (TOP = %d, %d / %d).",
             val, new_top, s->top, s->top + 1, STACK_CAP);
    emit_s_frame(tc, s, "done", msg, &new_top, 1, NULL);
    return;
  }

  if (strcmp(action, "pop") == 0) {
    if (s->top < 0) {
      emit_s_frame(tc, s, "error",
                   "STACK UNDERFLOW: top == -1 (stack is empty). Cannot pop element.",
                   NULL, 0, "\"stackEvent\":\"UNDERFLOW\"");
      return;
    }
    int cur = s->top;
    int removed = s->items[cur];
    snprintf(msg, sizeof(msg),
             "Inspecting TOP element %d at index %d for removal.", removed, cur);
    emit_s_frame(tc, s, "step", msg, &cur, 1, NULL);

    s->top--;
    if (s->top < 0) {
      snprintf(msg, sizeof(msg),
               "Popped %d. Stack is now empty (top = -1, 0 / %d).", removed, STACK_CAP);
      emit_s_frame(tc, s, "done", msg, NULL, 0, NULL);
    } else {
      int next_top = s->top;
      snprintf(msg, sizeof(msg),
               "Popped %d. Decremented TOP -> index %d (value %d, %d / %d).",
               removed, s->top, s->items[s->top], s->top + 1, STACK_CAP);
      emit_s_frame(tc, s, "done", msg, &next_top, 1, NULL);
    }
    return;
  }

  if (strcmp(action, "peek") == 0) {
    if (s->top < 0) {
      emit_s_frame(tc, s, "error",
                   "STACK UNDERFLOW: top == -1 (stack is empty). Nothing to peek.",
                   NULL, 0, "\"stackEvent\":\"UNDERFLOW\"");
      return;
    }
    int cur = s->top;
    snprintf(msg, sizeof(msg), "Peek TOP: value at index %d is %d.", cur, s->items[cur]);
    emit_s_frame(tc, s, "found", msg, &cur, 1, NULL);
    return;
  }

  emit_s_frame(tc, s, "error", "Unknown Stack action.", NULL, 0, NULL);
}
