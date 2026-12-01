#define _POSIX_C_SOURCE 200809L
#include "common.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void sb_init(StrBuf *sb) {
  sb->cap = 512;
  sb->len = 0;
  sb->data = (char *)malloc(sb->cap);
  if (sb->data) {
    sb->data[0] = '\0';
  }
}

void sb_free(StrBuf *sb) {
  free(sb->data);
  sb->data = NULL;
  sb->len = 0;
  sb->cap = 0;
}

void sb_reset(StrBuf *sb) {
  sb->len = 0;
  if (sb->data) {
    sb->data[0] = '\0';
  }
}

void sb_ensure(StrBuf *sb, size_t extra) {
  if (!sb->data) {
    sb_init(sb);
  }
  size_t needed = sb->len + extra + 1;
  if (needed <= sb->cap) {
    return;
  }
  size_t new_cap = sb->cap;
  while (new_cap < needed) {
    new_cap *= 2;
  }
  char *next = (char *)realloc(sb->data, new_cap);
  if (!next) {
    return;
  }
  sb->data = next;
  sb->cap = new_cap;
}

void sb_append_n(StrBuf *sb, const char *s, size_t n) {
  if (!s || n == 0) {
    return;
  }
  sb_ensure(sb, n);
  memcpy(sb->data + sb->len, s, n);
  sb->len += n;
  sb->data[sb->len] = '\0';
}

void sb_append_str(StrBuf *sb, const char *s) {
  if (!s) {
    return;
  }
  sb_append_n(sb, s, strlen(s));
}

void sb_append_char(StrBuf *sb, char c) {
  sb_ensure(sb, 1);
  sb->data[sb->len++] = c;
  sb->data[sb->len] = '\0';
}

void sb_appendf(StrBuf *sb, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  va_list ap_copy;
  va_copy(ap_copy, ap);
  int needed = vsnprintf(NULL, 0, fmt, ap);
  va_end(ap);
  if (needed < 0) {
    va_end(ap_copy);
    return;
  }
  sb_ensure(sb, (size_t)needed);
  vsnprintf(sb->data + sb->len, (size_t)needed + 1, fmt, ap_copy);
  va_end(ap_copy);
  sb->len += (size_t)needed;
}

void sb_append_json_str(StrBuf *sb, const char *s) {
  sb_append_char(sb, '"');
  if (s) {
    for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
      unsigned char ch = *p;
      switch (ch) {
        case '"':
          sb_append_str(sb, "\\\"");
          break;
        case '\\':
          sb_append_str(sb, "\\\\");
          break;
        case '\b':
          sb_append_str(sb, "\\b");
          break;
        case '\f':
          sb_append_str(sb, "\\f");
          break;
        case '\n':
          sb_append_str(sb, "\\n");
          break;
        case '\r':
          sb_append_str(sb, "\\r");
          break;
        case '\t':
          sb_append_str(sb, "\\t");
          break;
        default:
          if (ch < 0x20) {
            sb_appendf(sb, "\\u%04x", ch);
          } else {
            sb_append_char(sb, (char)ch);
          }
          break;
      }
    }
  }
  sb_append_char(sb, '"');
}

void sb_append_int_array(StrBuf *sb, const int *arr, int count) {
  sb_append_char(sb, '[');
  for (int i = 0; i < count; ++i) {
    if (i > 0) {
      sb_append_char(sb, ',');
    }
    sb_appendf(sb, "%d", arr[i]);
  }
  sb_append_char(sb, ']');
}

void trace_init(TraceCtx *tc) {
  sb_init(&tc->buf);
  sb_append_char(&tc->buf, '[');
  tc->count = 0;
}

void trace_free(TraceCtx *tc) {
  sb_free(&tc->buf);
  tc->count = 0;
}

void trace_emit(
    TraceCtx *tc,
    const char *status,
    const char *narration,
    const char *state_json,
    const int *active_ids,
    int active_count,
    const int *secondary_ids,
    int secondary_count,
    const char *extra_json) {
  if (tc->count > 0) {
    sb_append_char(&tc->buf, ',');
  }
  sb_append_str(&tc->buf, "{\"step\":");
  sb_appendf(&tc->buf, "%d", tc->count + 1);
  sb_append_str(&tc->buf, ",\"status\":");
  sb_append_json_str(&tc->buf, status ? status : "step");
  sb_append_str(&tc->buf, ",\"narration\":");
  sb_append_json_str(&tc->buf, narration ? narration : "");
  sb_append_str(&tc->buf, ",\"activeIds\":");
  sb_append_int_array(&tc->buf, active_ids, active_count);
  sb_append_str(&tc->buf, ",\"secondaryIds\":");
  sb_append_int_array(&tc->buf, secondary_ids, secondary_count);
  sb_append_str(&tc->buf, ",\"state\":");
  sb_append_str(&tc->buf, state_json ? state_json : "{}");
  if (extra_json && extra_json[0] != '\0') {
    sb_append_char(&tc->buf, ',');
    sb_append_str(&tc->buf, extra_json);
  }
  sb_append_char(&tc->buf, '}');
  tc->count++;
}

static const char *find_json_key(const char *json, const char *key) {
  if (!json || !key) {
    return NULL;
  }
  size_t klen = strlen(key);
  const char *p = json;
  bool in_str = false;
  while (*p) {
    if (*p == '"' && (p == json || *(p - 1) != '\\')) {
      if (!in_str) {
        const char *start = p + 1;
        const char *end = start;
        while (*end && !(*end == '"' && *(end - 1) != '\\')) {
          end++;
        }
        if (*end == '"' && (size_t)(end - start) == klen &&
            strncmp(start, key, klen) == 0) {
          const char *after = end + 1;
          while (*after && isspace((unsigned char)*after)) {
            after++;
          }
          if (*after == ':') {
            after++;
            while (*after && isspace((unsigned char)*after)) {
              after++;
            }
            return after;
          }
        }
        p = (*end == '"') ? end + 1 : end;
        continue;
      }
    }
    p++;
  }
  return NULL;
}

bool json_get_string(const char *json, const char *key, char *out, size_t out_cap) {
  if (!out || out_cap == 0) {
    return false;
  }
  out[0] = '\0';
  const char *val = find_json_key(json, key);
  if (!val || *val != '"') {
    return false;
  }
  val++;
  size_t i = 0;
  while (*val && *val != '"') {
    if (*val == '\\' && *(val + 1)) {
      val++;
      char esc = *val;
      char ch = esc;
      if (esc == 'n') ch = '\n';
      else if (esc == 'r') ch = '\r';
      else if (esc == 't') ch = '\t';
      if (i + 1 < out_cap) {
        out[i++] = ch;
      }
    } else {
      if (i + 1 < out_cap) {
        out[i++] = *val;
      }
    }
    val++;
  }
  out[i] = '\0';
  return true;
}

bool json_get_int(const char *json, const char *key, int *out_val) {
  if (!out_val) {
    return false;
  }
  const char *val = find_json_key(json, key);
  if (!val) {
    return false;
  }
  if (*val == '"') {
    val++;
  }
  if (*val != '-' && !isdigit((unsigned char)*val)) {
    return false;
  }
  char *endptr = NULL;
  long parsed = strtol(val, &endptr, 10);
  if (endptr == val) {
    return false;
  }
  *out_val = (int)parsed;
  return true;
}
