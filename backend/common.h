#ifndef DSA_COMMON_H
#define DSA_COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
  char *data;
  size_t len;
  size_t cap;
} StrBuf;

void sb_init(StrBuf *sb);
void sb_free(StrBuf *sb);
void sb_reset(StrBuf *sb);
void sb_ensure(StrBuf *sb, size_t extra);
void sb_append_n(StrBuf *sb, const char *s, size_t n);
void sb_append_str(StrBuf *sb, const char *s);
void sb_append_char(StrBuf *sb, char c);
void sb_appendf(StrBuf *sb, const char *fmt, ...);
void sb_append_json_str(StrBuf *sb, const char *s);
void sb_append_int_array(StrBuf *sb, const int *arr, int count);

typedef struct {
  StrBuf buf;
  int count;
} TraceCtx;

void trace_init(TraceCtx *tc);
void trace_free(TraceCtx *tc);

/*
 * Emits one JSON trace frame into tc->buf.
 * state_json: valid JSON object string representing current memory state.
 * active_ids / active_count: primary highlighted indices or node IDs.
 * secondary_ids / secondary_count: secondary pointers/indices (e.g. compare, swap, mid).
 * extra_json: NULL or additional comma-separated key/value JSON fields (without leading/trailing comma).
 */
void trace_emit(
    TraceCtx *tc,
    const char *status,
    const char *narration,
    const char *state_json,
    const int *active_ids,
    int active_count,
    const int *secondary_ids,
    int secondary_count,
    const char *extra_json);

/* Lightweight JSON parser helpers for incoming flat command objects */
bool json_get_string(const char *json, const char *key, char *out, size_t out_cap);
bool json_get_int(const char *json, const char *key, int *out_val);

#endif
