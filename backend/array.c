#include "dsa.h"

#include <stdio.h>
#include <string.h>

void array_init(ArrayDS *a) {
  memset(a->items, 0, sizeof(a->items));
  a->length = 0;
}

void array_snapshot(const ArrayDS *a, StrBuf *out) {
  sb_reset(out);
  sb_append_str(out, "{\"items\":");
  sb_append_int_array(out, a->items, a->length);
  sb_appendf(out, ",\"length\":%d,\"capacity\":%d}", a->length, ARRAY_CAP);
}

static void emit_arr_frame(TraceCtx *tc, const ArrayDS *a, const char *status,
                           const char *narration, const int *active, int act_n,
                           const int *sec, int sec_n, const char *extra_json) {
  StrBuf snap;
  sb_init(&snap);
  array_snapshot(a, &snap);
  trace_emit(tc, status, narration, snap.data, active, act_n, sec, sec_n, extra_json);
  sb_free(&snap);
}

void array_exec(ArrayDS *a, const char *action, const char *payload_json, TraceCtx *tc) {
  char msg[224];

  if (strcmp(action, "snapshot") == 0) {
    emit_arr_frame(tc, a, "done",
                   a->length == 0 ? "Array is empty (length = 0)." : "Current Array memory state.",
                   NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "clear") == 0) {
    array_init(a);
    emit_arr_frame(tc, a, "done", "Cleared Array: reset length = 0.", NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "insert_index") == 0) {
    int val = 0;
    int idx = 0;
    if (!json_get_int(payload_json, "value", &val) ||
        !json_get_int(payload_json, "index", &idx)) {
      emit_arr_frame(tc, a, "error", "Invalid input: provide integer value and index.",
                     NULL, 0, NULL, 0, NULL);
      return;
    }
    if (a->length >= ARRAY_CAP) {
      snprintf(msg, sizeof(msg),
               "STACK OVERFLOW: Array capacity (%d) reached. Cannot insert %d.",
               ARRAY_CAP, val);
      emit_arr_frame(tc, a, "error", msg, NULL, 0, NULL, 0, "\"stackEvent\":\"OVERFLOW\"");
      return;
    }
    if (idx < 0 || idx > a->length) {
      snprintf(msg, sizeof(msg), "Index %d out of bounds (valid: 0 to %d).", idx, a->length);
      emit_arr_frame(tc, a, "error", msg, NULL, 0, NULL, 0, NULL);
      return;
    }

    if (idx < a->length) {
      snprintf(msg, sizeof(msg),
               "Preparing to insert %d at index %d: shifting elements [%d..%d] right.",
               val, idx, idx, a->length - 1);
      emit_arr_frame(tc, a, "step", msg, &idx, 1, NULL, 0, NULL);
    }

    for (int i = a->length; i > idx; --i) {
      a->items[i] = a->items[i - 1];
      int sec[2] = {i - 1, i};
      snprintf(msg, sizeof(msg), "Shifted arr[%d] (%d) -> arr[%d].", i - 1, a->items[i], i);
      a->length++;
      emit_arr_frame(tc, a, "step", msg, &i, 1, sec, 2, NULL);
      a->length--;
    }

    a->items[idx] = val;
    a->length++;
    snprintf(msg, sizeof(msg), "Inserted %d at index %d (length = %d).", val, idx, a->length);
    emit_arr_frame(tc, a, "done", msg, &idx, 1, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "delete_index") == 0) {
    int idx = 0;
    if (!json_get_int(payload_json, "index", &idx)) {
      emit_arr_frame(tc, a, "error", "Invalid input: provide an integer index.",
                     NULL, 0, NULL, 0, NULL);
      return;
    }
    if (a->length == 0) {
      emit_arr_frame(tc, a, "error",
                     "STACK UNDERFLOW: Array is empty (length = 0). Cannot delete.",
                     NULL, 0, NULL, 0, "\"stackEvent\":\"UNDERFLOW\"");
      return;
    }
    if (idx < 0 || idx >= a->length) {
      snprintf(msg, sizeof(msg), "Index %d out of bounds (valid: 0 to %d).", idx, a->length - 1);
      emit_arr_frame(tc, a, "error", msg, NULL, 0, NULL, 0, NULL);
      return;
    }

    int removed = a->items[idx];
    snprintf(msg, sizeof(msg), "Selecting arr[%d] = %d for deletion.", idx, removed);
    emit_arr_frame(tc, a, "step", msg, &idx, 1, NULL, 0, NULL);

    for (int i = idx; i < a->length - 1; ++i) {
      a->items[i] = a->items[i + 1];
      int next_i = i + 1;
      snprintf(msg, sizeof(msg), "Shifted arr[%d] (%d) left into arr[%d].", i + 1, a->items[i], i);
      emit_arr_frame(tc, a, "step", msg, &i, 1, &next_i, 1, NULL);
    }
    a->length--;
    snprintf(msg, sizeof(msg), "Deleted element %d at index %d (length = %d).", removed, idx, a->length);
    emit_arr_frame(tc, a, "done", msg, NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "update_index") == 0) {
    int val = 0;
    int idx = 0;
    if (!json_get_int(payload_json, "value", &val) ||
        !json_get_int(payload_json, "index", &idx)) {
      emit_arr_frame(tc, a, "error", "Invalid input: provide integer index and value.",
                     NULL, 0, NULL, 0, NULL);
      return;
    }
    if (a->length == 0) {
      emit_arr_frame(tc, a, "error",
                     "STACK UNDERFLOW: Array is empty (length = 0). Cannot update.",
                     NULL, 0, NULL, 0, "\"stackEvent\":\"UNDERFLOW\"");
      return;
    }
    if (idx < 0 || idx >= a->length) {
      snprintf(msg, sizeof(msg), "Index %d out of bounds (valid: 0 to %d).",
               idx, a->length - 1);
      emit_arr_frame(tc, a, "error", msg, NULL, 0, NULL, 0, NULL);
      return;
    }

    int old_val = a->items[idx];
    snprintf(msg, sizeof(msg), "Reading arr[%d] = %d before O(1) update.", idx, old_val);
    emit_arr_frame(tc, a, "step", msg, &idx, 1, NULL, 0, NULL);

    a->items[idx] = val;
    snprintf(msg, sizeof(msg), "Updated arr[%d]: %d -> %d in O(1) time.", idx, old_val, val);
    emit_arr_frame(tc, a, "done", msg, &idx, 1, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "linear_search") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_arr_frame(tc, a, "error", "Invalid input: provide target value.",
                     NULL, 0, NULL, 0, NULL);
      return;
    }
    if (a->length == 0) {
      emit_arr_frame(tc, a, "not_found", "Linear Search: Array is empty (length = 0).",
                     NULL, 0, NULL, 0, NULL);
      return;
    }
    for (int i = 0; i < a->length; ++i) {
      if (a->items[i] == val) {
        snprintf(msg, sizeof(msg), "Linear Search: Found %d at index %d!", val, i);
        emit_arr_frame(tc, a, "found", msg, &i, 1, NULL, 0, NULL);
        return;
      }
      snprintf(msg, sizeof(msg), "Linear Search: arr[%d] (%d) != %d.", i, a->items[i], val);
      emit_arr_frame(tc, a, "step", msg, &i, 1, NULL, 0, NULL);
    }
    snprintf(msg, sizeof(msg), "Linear Search: %d not found in array.", val);
    emit_arr_frame(tc, a, "not_found", msg, NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "binary_search") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_arr_frame(tc, a, "error", "Invalid input: provide target value.",
                     NULL, 0, NULL, 0, NULL);
      return;
    }
    if (a->length == 0) {
      emit_arr_frame(tc, a, "not_found", "Binary Search: Array is empty (length = 0).",
                     NULL, 0, NULL, 0, NULL);
      return;
    }
    for (int i = 1; i < a->length; ++i) {
      if (a->items[i] < a->items[i - 1]) {
        int bad[2] = {i - 1, i};
        snprintf(msg, sizeof(msg),
                 "Binary Search requires sorted ascending order: arr[%d]=%d > arr[%d]=%d.",
                 i - 1, a->items[i - 1], i, a->items[i]);
        emit_arr_frame(tc, a, "error", msg, bad, 2, NULL, 0, NULL);
        return;
      }
    }

    int low = 0;
    int high = a->length - 1;
    char extra[96];
    while (low <= high) {
      int mid = low + (high - low) / 2;
      int bounds[2] = {low, high};
      snprintf(extra, sizeof(extra), "\"pointers\":{\"low\":%d,\"mid\":%d,\"high\":%d}",
               low, mid, high);
      if (a->items[mid] == val) {
        snprintf(msg, sizeof(msg),
                 "Binary Search: low=%d, high=%d, mid=%d. Found %d at index %d!",
                 low, high, mid, val, mid);
        emit_arr_frame(tc, a, "found", msg, &mid, 1, bounds, 2, extra);
        return;
      } else if (a->items[mid] < val) {
        snprintf(msg, sizeof(msg),
                 "Binary Search: low=%d, high=%d, mid=%d. arr[%d]=%d < %d -> search right half.",
                 low, high, mid, mid, a->items[mid], val);
        emit_arr_frame(tc, a, "step", msg, &mid, 1, bounds, 2, extra);
        low = mid + 1;
      } else {
        snprintf(msg, sizeof(msg),
                 "Binary Search: low=%d, high=%d, mid=%d. arr[%d]=%d > %d -> search left half.",
                 low, high, mid, mid, a->items[mid], val);
        emit_arr_frame(tc, a, "step", msg, &mid, 1, bounds, 2, extra);
        high = mid - 1;
      }
    }
    snprintf(msg, sizeof(msg), "Binary Search: low > high; %d not found in array.", val);
    emit_arr_frame(tc, a, "not_found", msg, NULL, 0, NULL, 0, NULL);
    return;
  }

  emit_arr_frame(tc, a, "error", "Unknown Array action.", NULL, 0, NULL, 0, NULL);
}
