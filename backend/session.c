#include "dsa.h"

#include <string.h>

void dsa_session_init(DSASession *sess) {
  queue_init(&sess->queue);
  cqueue_init(&sess->circular_queue);
  pqueue_init(&sess->priority_queue);
  stack_init(&sess->stack);
  ll_init(&sess->linked_list);
  dll_init(&sess->doubly_linked_list);
  array_init(&sess->array);
  graph_init(&sess->graph);
  bst_init(&sess->bst);
  infix_init(&sess->infix);
}

void dsa_session_free(DSASession *sess) {
  ll_free(&sess->linked_list);
  dll_free(&sess->doubly_linked_list);
  bst_free(&sess->bst);
}

void dsa_session_all_snapshots(const DSASession *sess, StrBuf *out) {
  StrBuf tmp;
  sb_init(&tmp);
  sb_reset(out);

  sb_append_char(out, '{');

  queue_snapshot(&sess->queue, &tmp);
  sb_append_str(out, "\"queue\":");
  sb_append_str(out, tmp.data);

  cqueue_snapshot(&sess->circular_queue, &tmp);
  sb_append_str(out, ",\"circular_queue\":");
  sb_append_str(out, tmp.data);

  pqueue_snapshot(&sess->priority_queue, &tmp);
  sb_append_str(out, ",\"priority_queue\":");
  sb_append_str(out, tmp.data);

  stack_snapshot(&sess->stack, &tmp);
  sb_append_str(out, ",\"stack\":");
  sb_append_str(out, tmp.data);

  ll_snapshot(&sess->linked_list, &tmp);
  sb_append_str(out, ",\"linked_list\":");
  sb_append_str(out, tmp.data);

  dll_snapshot(&sess->doubly_linked_list, &tmp);
  sb_append_str(out, ",\"doubly_linked_list\":");
  sb_append_str(out, tmp.data);

  array_snapshot(&sess->array, &tmp);
  sb_append_str(out, ",\"array\":");
  sb_append_str(out, tmp.data);

  graph_snapshot(&sess->graph, &tmp);
  sb_append_str(out, ",\"graph\":");
  sb_append_str(out, tmp.data);

  bst_snapshot(&sess->bst, &tmp);
  sb_append_str(out, ",\"bst\":");
  sb_append_str(out, tmp.data);

  infix_snapshot(&sess->infix, &tmp);
  sb_append_str(out, ",\"infix\":");
  sb_append_str(out, tmp.data);

  sb_append_char(out, '}');
  sb_free(&tmp);
}

void dsa_session_dispatch(DSASession *sess, const char *request_json, StrBuf *response_json) {
  char module[32] = {0};
  char action[32] = {0};
  char req_id[64] = {0};

  sb_reset(response_json);

  json_get_string(request_json, "module", module, sizeof(module));
  json_get_string(request_json, "action", action, sizeof(action));
  json_get_string(request_json, "requestId", req_id, sizeof(req_id));

  if (strcmp(module, "all") == 0 && strcmp(action, "init") == 0) {
    StrBuf all;
    sb_init(&all);
    dsa_session_all_snapshots(sess, &all);
    sb_append_str(response_json, "{\"type\":\"init\",\"states\":");
    sb_append_str(response_json, all.data);
    if (req_id[0] != '\0') {
      sb_append_str(response_json, ",\"requestId\":");
      sb_append_json_str(response_json, req_id);
    }
    sb_append_char(response_json, '}');
    sb_free(&all);
    return;
  }

  if (strcmp(module, "all") == 0 && strcmp(action, "reset") == 0) {
    dsa_session_free(sess);
    dsa_session_init(sess);
    StrBuf all;
    sb_init(&all);
    dsa_session_all_snapshots(sess, &all);
    sb_append_str(response_json, "{\"type\":\"init\",\"states\":");
    sb_append_str(response_json, all.data);
    if (req_id[0] != '\0') {
      sb_append_str(response_json, ",\"requestId\":");
      sb_append_json_str(response_json, req_id);
    }
    sb_append_char(response_json, '}');
    sb_free(&all);
    return;
  }

  TraceCtx tc;
  trace_init(&tc);

  StrBuf final_state;
  sb_init(&final_state);

  if (strcmp(module, "queue") == 0) {
    queue_exec(&sess->queue, action, request_json, &tc);
    queue_snapshot(&sess->queue, &final_state);
  } else if (strcmp(module, "circular_queue") == 0) {
    cqueue_exec(&sess->circular_queue, action, request_json, &tc);
    cqueue_snapshot(&sess->circular_queue, &final_state);
  } else if (strcmp(module, "priority_queue") == 0) {
    pqueue_exec(&sess->priority_queue, action, request_json, &tc);
    pqueue_snapshot(&sess->priority_queue, &final_state);
  } else if (strcmp(module, "stack") == 0) {
    stack_exec(&sess->stack, action, request_json, &tc);
    stack_snapshot(&sess->stack, &final_state);
  } else if (strcmp(module, "linked_list") == 0) {
    ll_exec(&sess->linked_list, action, request_json, &tc);
    ll_snapshot(&sess->linked_list, &final_state);
  } else if (strcmp(module, "doubly_linked_list") == 0) {
    dll_exec(&sess->doubly_linked_list, action, request_json, &tc);
    dll_snapshot(&sess->doubly_linked_list, &final_state);
  } else if (strcmp(module, "array") == 0) {
    array_exec(&sess->array, action, request_json, &tc);
    array_snapshot(&sess->array, &final_state);
  } else if (strcmp(module, "graph") == 0) {
    graph_exec(&sess->graph, action, request_json, &tc);
    graph_snapshot(&sess->graph, &final_state);
  } else if (strcmp(module, "bst") == 0) {
    bst_exec(&sess->bst, action, request_json, &tc);
    bst_snapshot(&sess->bst, &final_state);
  } else if (strcmp(module, "infix") == 0) {
    infix_exec(&sess->infix, action, request_json, &tc);
    infix_snapshot(&sess->infix, &final_state);
  } else {
    sb_append_str(&final_state, "{}");
    trace_emit(&tc, "error", "Unknown module specified.", "{}", NULL, 0, NULL, 0, NULL);
  }

  sb_append_char(&tc.buf, ']');

  sb_append_str(response_json, "{\"type\":\"trace\",\"module\":");
  sb_append_json_str(response_json, module);
  sb_append_str(response_json, ",\"action\":");
  sb_append_json_str(response_json, action);
  if (req_id[0] != '\0') {
    sb_append_str(response_json, ",\"requestId\":");
    sb_append_json_str(response_json, req_id);
  }
  sb_append_str(response_json, ",\"frames\":");
  sb_append_str(response_json, tc.buf.data);
  sb_append_str(response_json, ",\"state\":");
  sb_append_str(response_json, final_state.data);
  sb_append_char(response_json, '}');

  sb_free(&final_state);
  trace_free(&tc);
}
