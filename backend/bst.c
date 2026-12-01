#include "dsa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void bst_init(BSTDS *t) {
  t->root = NULL;
  t->size = 0;
  t->next_id = 1;
}

static void bst_free_nodes(BSTNode *node) {
  if (!node) return;
  bst_free_nodes(node->left);
  bst_free_nodes(node->right);
  free(node);
}

void bst_free(BSTDS *t) {
  bst_free_nodes(t->root);
  t->root = NULL;
  t->size = 0;
}

static void append_bst_nodes_preorder(const BSTNode *node, StrBuf *out, int *count) {
  if (!node) return;
  if (*count > 0) sb_append_char(out, ',');
  char addr_buf[32];
  snprintf(addr_buf, sizeof(addr_buf), "0x%llx", (unsigned long long)(uintptr_t)node);

  sb_appendf(out, "{\"id\":%d,\"value\":%d,", node->id, node->value);
  if (node->left) {
    sb_appendf(out, "\"leftId\":%d,", node->left->id);
  } else {
    sb_append_str(out, "\"leftId\":null,");
  }
  if (node->right) {
    sb_appendf(out, "\"rightId\":%d,", node->right->id);
  } else {
    sb_append_str(out, "\"rightId\":null,");
  }
  sb_append_str(out, "\"addr\":");
  sb_append_json_str(out, addr_buf);
  sb_append_char(out, '}');
  (*count)++;

  append_bst_nodes_preorder(node->left, out, count);
  append_bst_nodes_preorder(node->right, out, count);
}

void bst_snapshot(const BSTDS *t, StrBuf *out) {
  sb_reset(out);
  sb_append_str(out, "{");
  if (t->root) {
    sb_appendf(out, "\"rootId\":%d,", t->root->id);
  } else {
    sb_append_str(out, "\"rootId\":null,");
  }
  sb_appendf(out, "\"size\":%d,\"nodes\":[", t->size);
  int count = 0;
  append_bst_nodes_preorder(t->root, out, &count);
  sb_append_str(out, "]}");
}

static void emit_bst_frame(TraceCtx *tc, const BSTDS *t, const char *status,
                           const char *narration, const int *active, int act_n,
                           const int *sec, int sec_n, const int *trav_vals,
                           int trav_n, const char *trav_mode) {
  StrBuf snap;
  StrBuf extra;
  sb_init(&snap);
  sb_init(&extra);
  bst_snapshot(t, &snap);

  if (trav_mode) {
    sb_append_str(&extra, "\"traversal\":{\"mode\":");
    sb_append_json_str(&extra, trav_mode);
    sb_append_str(&extra, ",\"order\":");
    sb_append_int_array(&extra, trav_vals, trav_n);
    sb_append_char(&extra, '}');
  }

  trace_emit(tc, status, narration, snap.data, active, act_n, sec, sec_n,
             trav_mode ? extra.data : NULL);
  sb_free(&snap);
  sb_free(&extra);
}

static void run_traversal(const BSTDS *t, const BSTNode *node, int mode,
                          TraceCtx *tc, int *order, int *order_len) {
  if (!node) return;
  const char *mode_name = (mode == 0) ? "Inorder" : (mode == 1) ? "Preorder" : "Postorder";
  char msg[192];

  if (mode == 1) {
    order[(*order_len)++] = node->value;
    int nid = node->id;
    snprintf(msg, sizeof(msg), "Preorder: visiting node %d (%p).", node->value, (void *)node);
    emit_bst_frame(tc, t, "step", msg, &nid, 1, NULL, 0, order, *order_len, mode_name);
  }

  run_traversal(t, node->left, mode, tc, order, order_len);

  if (mode == 0) {
    order[(*order_len)++] = node->value;
    int nid = node->id;
    snprintf(msg, sizeof(msg), "Inorder: visiting node %d (%p).", node->value, (void *)node);
    emit_bst_frame(tc, t, "step", msg, &nid, 1, NULL, 0, order, *order_len, mode_name);
  }

  run_traversal(t, node->right, mode, tc, order, order_len);

  if (mode == 2) {
    order[(*order_len)++] = node->value;
    int nid = node->id;
    snprintf(msg, sizeof(msg), "Postorder: visiting node %d (%p).", node->value, (void *)node);
    emit_bst_frame(tc, t, "step", msg, &nid, 1, NULL, 0, order, *order_len, mode_name);
  }
}

void bst_exec(BSTDS *t, const char *action, const char *payload_json, TraceCtx *tc) {
  char msg[224];

  if (strcmp(action, "snapshot") == 0) {
    emit_bst_frame(tc, t, "done",
                   t->root == NULL ? "BST is empty (root = NULL)." : "Current BST memory state.",
                   NULL, 0, NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "clear") == 0) {
    bst_free(t);
    t->next_id = 1;
    emit_bst_frame(tc, t, "done", "Freed all BSTNode allocations; reset root = NULL.",
                   NULL, 0, NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "insert") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_bst_frame(tc, t, "error", "Invalid input: enter an integer value.",
                     NULL, 0, NULL, 0, NULL, 0, NULL);
      return;
    }
    if (t->size >= 31) {
      emit_bst_frame(tc, t, "error", "BST limit (31 nodes) reached for visualization.",
                     NULL, 0, NULL, 0, NULL, 0, NULL);
      return;
    }

    if (!t->root) {
      BSTNode *node = (BSTNode *)malloc(sizeof(BSTNode));
      if (!node) {
        emit_bst_frame(tc, t, "error", "Memory allocation failed.", NULL, 0, NULL, 0, NULL, 0, NULL);
        return;
      }
      node->id = t->next_id++;
      node->value = val;
      node->left = NULL;
      node->right = NULL;
      t->root = node;
      t->size = 1;
      int nid = node->id;
      snprintf(msg, sizeof(msg), "Tree was empty (root = NULL). Allocated %d (%p) as ROOT.",
               val, (void *)node);
      emit_bst_frame(tc, t, "done", msg, &nid, 1, NULL, 0, NULL, 0, NULL);
      return;
    }

    BSTNode *curr = t->root;
    BSTNode *parent = NULL;
    while (curr) {
      int cid = curr->id;
      if (val == curr->value) {
        snprintf(msg, sizeof(msg), "Duplicate value %d ignored (BST requires unique keys).", val);
        emit_bst_frame(tc, t, "error", msg, &cid, 1, NULL, 0, NULL, 0, NULL);
        return;
      }
      parent = curr;
      if (val < curr->value) {
        snprintf(msg, sizeof(msg), "Comparing %d < %d -> moving to left child.", val, curr->value);
        emit_bst_frame(tc, t, "step", msg, &cid, 1, NULL, 0, NULL, 0, NULL);
        curr = curr->left;
      } else {
        snprintf(msg, sizeof(msg), "Comparing %d > %d -> moving to right child.", val, curr->value);
        emit_bst_frame(tc, t, "step", msg, &cid, 1, NULL, 0, NULL, 0, NULL);
        curr = curr->right;
      }
    }

    BSTNode *node = (BSTNode *)malloc(sizeof(BSTNode));
    if (!node) {
      emit_bst_frame(tc, t, "error", "Memory allocation failed.", NULL, 0, NULL, 0, NULL, 0, NULL);
      return;
    }
    node->id = t->next_id++;
    node->value = val;
    node->left = NULL;
    node->right = NULL;

    if (val < parent->value) {
      parent->left = node;
    } else {
      parent->right = node;
    }
    t->size++;
    int nid = node->id;
    int pid = parent->id;
    snprintf(msg, sizeof(msg), "Allocated %d (%p) as %s child of %d.",
             val, (void *)node, (val < parent->value) ? "left" : "right", parent->value);
    emit_bst_frame(tc, t, "done", msg, &nid, 1, &pid, 1, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "search") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_bst_frame(tc, t, "error", "Invalid input: enter an integer value to search.",
                     NULL, 0, NULL, 0, NULL, 0, NULL);
      return;
    }
    if (!t->root) {
      emit_bst_frame(tc, t, "not_found", "Search aborted: BST is empty (root = NULL).",
                     NULL, 0, NULL, 0, NULL, 0, NULL);
      return;
    }

    BSTNode *curr = t->root;
    while (curr) {
      int cid = curr->id;
      if (val == curr->value) {
        snprintf(msg, sizeof(msg), "Found %d at node (%p)!", val, (void *)curr);
        emit_bst_frame(tc, t, "found", msg, &cid, 1, NULL, 0, NULL, 0, NULL);
        return;
      }
      if (val < curr->value) {
        snprintf(msg, sizeof(msg), "%d < %d -> branching left.", val, curr->value);
        emit_bst_frame(tc, t, "step", msg, &cid, 1, NULL, 0, NULL, 0, NULL);
        curr = curr->left;
      } else {
        snprintf(msg, sizeof(msg), "%d > %d -> branching right.", val, curr->value);
        emit_bst_frame(tc, t, "step", msg, &cid, 1, NULL, 0, NULL, 0, NULL);
        curr = curr->right;
      }
    }
    snprintf(msg, sizeof(msg), "Reached NULL: value %d is not in the BST.", val);
    emit_bst_frame(tc, t, "not_found", msg, NULL, 0, NULL, 0, NULL, 0, NULL);
    return;
  }

  if (strcmp(action, "delete") == 0) {
    int val = 0;
    if (!json_get_int(payload_json, "value", &val)) {
      emit_bst_frame(tc, t, "error", "Invalid input: enter an integer value to delete.",
                     NULL, 0, NULL, 0, NULL, 0, NULL);
      return;
    }
    if (!t->root) {
      emit_bst_frame(tc, t, "error", "Cannot delete: BST is empty (root = NULL).",
                     NULL, 0, NULL, 0, NULL, 0, NULL);
      return;
    }

    BSTNode *curr = t->root;
    BSTNode *parent = NULL;
    while (curr && curr->value != val) {
      int cid = curr->id;
      parent = curr;
      if (val < curr->value) {
        snprintf(msg, sizeof(msg), "Searching for %d: %d < %d -> moving left.", val, val, curr->value);
        emit_bst_frame(tc, t, "step", msg, &cid, 1, NULL, 0, NULL, 0, NULL);
        curr = curr->left;
      } else {
        snprintf(msg, sizeof(msg), "Searching for %d: %d > %d -> moving right.", val, val, curr->value);
        emit_bst_frame(tc, t, "step", msg, &cid, 1, NULL, 0, NULL, 0, NULL);
        curr = curr->right;
      }
    }

    if (!curr) {
      snprintf(msg, sizeof(msg), "Value %d not found in BST.", val);
      emit_bst_frame(tc, t, "not_found", msg, NULL, 0, NULL, 0, NULL, 0, NULL);
      return;
    }

    int target_id = curr->id;
    snprintf(msg, sizeof(msg), "Located target node %d (%p) for deletion.", val, (void *)curr);
    emit_bst_frame(tc, t, "step", msg, &target_id, 1, NULL, 0, NULL, 0, NULL);

    if (!curr->left || !curr->right) {
      BSTNode *child = curr->left ? curr->left : curr->right;
      if (!parent) {
        t->root = child;
      } else if (parent->left == curr) {
        parent->left = child;
      } else {
        parent->right = child;
      }
      free(curr);
      t->size--;
      snprintf(msg, sizeof(msg), "Deleted %d and freed node memory (size = %d).", val, t->size);
      emit_bst_frame(tc, t, "done", msg, NULL, 0, NULL, 0, NULL, 0, NULL);
    } else {
      BSTNode *succ_parent = curr;
      BSTNode *succ = curr->right;
      while (succ->left) {
        int sid = succ->id;
        snprintf(msg, sizeof(msg), "Finding inorder successor: visiting %d.", succ->value);
        emit_bst_frame(tc, t, "step", msg, &target_id, 1, &sid, 1, NULL, 0, NULL);
        succ_parent = succ;
        succ = succ->left;
      }
      int sid = succ->id;
      snprintf(msg, sizeof(msg),
               "Inorder successor is %d. Copying value into target node and freeing successor.",
               succ->value);
      emit_bst_frame(tc, t, "step", msg, &target_id, 1, &sid, 1, NULL, 0, NULL);

      curr->value = succ->value;
      if (succ_parent->left == succ) {
        succ_parent->left = succ->right;
      } else {
        succ_parent->right = succ->right;
      }
      free(succ);
      t->size--;
      snprintf(msg, sizeof(msg), "Deleted %d; replaced with inorder successor %d (size = %d).",
               val, curr->value, t->size);
      emit_bst_frame(tc, t, "done", msg, &target_id, 1, NULL, 0, NULL, 0, NULL);
    }
    return;
  }

  if (strcmp(action, "inorder") == 0 || strcmp(action, "preorder") == 0 ||
      strcmp(action, "postorder") == 0) {
    if (!t->root) {
      emit_bst_frame(tc, t, "error", "Cannot traverse: BST is empty (root = NULL).",
                     NULL, 0, NULL, 0, NULL, 0, NULL);
      return;
    }
    int mode = (strcmp(action, "inorder") == 0) ? 0
             : (strcmp(action, "preorder") == 0) ? 1
             : 2;
    const char *mode_name = (mode == 0) ? "Inorder" : (mode == 1) ? "Preorder" : "Postorder";
    int order[64];
    int order_len = 0;
    run_traversal(t, t->root, mode, tc, order, &order_len);
    snprintf(msg, sizeof(msg), "%s traversal complete (%d nodes visited).", mode_name, order_len);
    emit_bst_frame(tc, t, "done", msg, NULL, 0, NULL, 0, order, order_len, mode_name);
    return;
  }

  emit_bst_frame(tc, t, "error", "Unknown BST action.", NULL, 0, NULL, 0, NULL, 0, NULL);
}
