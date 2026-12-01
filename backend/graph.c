#include "dsa.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

void graph_init(GraphDS *g) {
  memset(g->vertices, 0, sizeof(g->vertices));
  memset(g->adj, 0, sizeof(g->adj));
  g->num_vertices = 0;
  g->num_edges = 0;
}

static int find_vertex(const GraphDS *g, const char *label) {
  for (int i = 0; i < g->num_vertices; ++i) {
    if (strcmp(g->vertices[i].label, label) == 0) {
      return i;
    }
  }
  return -1;
}

static void trim_label(char *s) {
  size_t len = strlen(s);
  while (len > 0 && isspace((unsigned char)s[len - 1])) {
    s[--len] = '\0';
  }
  size_t start = 0;
  while (s[start] && isspace((unsigned char)s[start])) {
    start++;
  }
  if (start > 0) {
    memmove(s, s + start, strlen(s + start) + 1);
  }
}

void graph_snapshot(const GraphDS *g, StrBuf *out) {
  sb_reset(out);
  sb_appendf(out, "{\"numVertices\":%d,\"numEdges\":%d,\"vertices\":[",
             g->num_vertices, g->num_edges);
  for (int i = 0; i < g->num_vertices; ++i) {
    if (i > 0) sb_append_char(out, ',');
    sb_appendf(out, "{\"id\":%d,\"label\":", g->vertices[i].id);
    sb_append_json_str(out, g->vertices[i].label);
    sb_append_char(out, '}');
  }
  sb_append_str(out, "],\"edges\":[");
  int e_count = 0;
  for (int i = 0; i < g->num_vertices; ++i) {
    for (int j = i + 1; j < g->num_vertices; ++j) {
      if (g->adj[i][j]) {
        if (e_count > 0) sb_append_char(out, ',');
        sb_appendf(out, "{\"from\":%d,\"to\":%d}", i, j);
        e_count++;
      }
    }
  }
  sb_append_str(out, "]}");
}

static void append_label_list(StrBuf *sb, const GraphDS *g, const int *ids, int count) {
  sb_append_char(sb, '[');
  for (int i = 0; i < count; ++i) {
    if (i > 0) sb_append_char(sb, ',');
    sb_append_json_str(sb, g->vertices[ids[i]].label);
  }
  sb_append_char(sb, ']');
}

static void emit_graph_frame(TraceCtx *tc, const GraphDS *g, const char *status,
                             const char *narration, const int *active, int act_n,
                             const int *sec, int sec_n, const char *mode,
                             const int *aux_ids, int aux_n,
                             const int *vis_ids, int vis_n) {
  StrBuf snap;
  StrBuf extra;
  sb_init(&snap);
  sb_init(&extra);
  graph_snapshot(g, &snap);

  if (mode) {
    sb_append_str(&extra, "\"aux\":{\"mode\":");
    sb_append_json_str(&extra, mode);
    sb_append_str(&extra, ",\"container\":");
    append_label_list(&extra, g, aux_ids, aux_n);
    sb_append_str(&extra, ",\"visited\":");
    append_label_list(&extra, g, vis_ids, vis_n);
    sb_append_char(&extra, '}');
  }

  trace_emit(tc, status, narration, snap.data, active, act_n, sec, sec_n,
             mode ? extra.data : NULL);
  sb_free(&snap);
  sb_free(&extra);
}

void graph_exec(GraphDS *g, const char *action, const char *payload_json, TraceCtx *tc) {
  char msg[256];

  if (strcmp(action, "snapshot") == 0) {
    emit_graph_frame(tc, g, "done",
                     g->num_vertices == 0 ? "Graph is empty (0 vertices, 0 edges)."
                                          : "Current Graph memory state.",
                     NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "clear") == 0) {
    graph_init(g);
    emit_graph_frame(tc, g, "done", "Cleared Graph: 0 vertices and 0 edges.",
                     NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "add_vertex") == 0) {
    char label[16];
    if (!json_get_string(payload_json, "label", label, sizeof(label))) {
      emit_graph_frame(tc, g, "error", "Invalid input: enter a vertex label (e.g. A).",
                       NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }
    trim_label(label);
    if (label[0] == '\0') {
      emit_graph_frame(tc, g, "error", "Vertex label cannot be empty.",
                       NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }
    if (find_vertex(g, label) != -1) {
      snprintf(msg, sizeof(msg), "Vertex '%s' already exists in Graph.", label);
      emit_graph_frame(tc, g, "error", msg, NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }
    if (g->num_vertices >= GRAPH_MAX_VERTICES) {
      snprintf(msg, sizeof(msg), "Graph vertex limit (%d) reached.", GRAPH_MAX_VERTICES);
      emit_graph_frame(tc, g, "error", msg, NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }

    int id = g->num_vertices;
    g->vertices[id].id = id;
    snprintf(g->vertices[id].label, sizeof(g->vertices[id].label), "%s", label);
    g->num_vertices++;

    snprintf(msg, sizeof(msg), "Added vertex '%s' (id=%d, total vertices=%d).",
             label, id, g->num_vertices);
    emit_graph_frame(tc, g, "done", msg, &id, 1, NULL, 0, NULL, NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "add_edge") == 0) {
    char u_lbl[16], v_lbl[16];
    if (!json_get_string(payload_json, "from", u_lbl, sizeof(u_lbl)) ||
        !json_get_string(payload_json, "to", v_lbl, sizeof(v_lbl))) {
      emit_graph_frame(tc, g, "error", "Select both source and destination vertices.",
                       NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }
    trim_label(u_lbl);
    trim_label(v_lbl);
    int u = find_vertex(g, u_lbl);
    int v = find_vertex(g, v_lbl);
    if (u == -1 || v == -1) {
      emit_graph_frame(tc, g, "error", "Both vertices must exist in the Graph first.",
                       NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }
    if (u == v) {
      emit_graph_frame(tc, g, "error", "Self-loops are not allowed (pick two distinct vertices).",
                       NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }
    if (g->adj[u][v]) {
      snprintf(msg, sizeof(msg), "Edge (%s - %s) already exists.", u_lbl, v_lbl);
      emit_graph_frame(tc, g, "error", msg, NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }

    g->adj[u][v] = true;
    g->adj[v][u] = true;
    g->num_edges++;
    int pair[2] = {u, v};
    snprintf(msg, sizeof(msg), "Added undirected edge %s <-> %s (total edges=%d).",
             u_lbl, v_lbl, g->num_edges);
    emit_graph_frame(tc, g, "done", msg, pair, 2, NULL, 0, NULL, NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "remove_edge") == 0) {
    char u_lbl[16], v_lbl[16];
    if (!json_get_string(payload_json, "from", u_lbl, sizeof(u_lbl)) ||
        !json_get_string(payload_json, "to", v_lbl, sizeof(v_lbl))) {
      emit_graph_frame(tc, g, "error", "Select both vertices of the edge to remove.",
                       NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }
    trim_label(u_lbl);
    trim_label(v_lbl);
    int u = find_vertex(g, u_lbl);
    int v = find_vertex(g, v_lbl);
    if (u == -1 || v == -1 || !g->adj[u][v]) {
      snprintf(msg, sizeof(msg), "Edge (%s - %s) does not exist.", u_lbl, v_lbl);
      emit_graph_frame(tc, g, "error", msg, NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }

    int pair[2] = {u, v};
    snprintf(msg, sizeof(msg), "Removing edge %s <-> %s from adjacency matrix.", u_lbl, v_lbl);
    emit_graph_frame(tc, g, "step", msg, pair, 2, NULL, 0, NULL, NULL, 0, NULL, 0);

    g->adj[u][v] = false;
    g->adj[v][u] = false;
    g->num_edges--;
    snprintf(msg, sizeof(msg), "Removed edge %s <-> %s (total edges=%d).",
             u_lbl, v_lbl, g->num_edges);
    emit_graph_frame(tc, g, "done", msg, NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
    return;
  }

  if (strcmp(action, "bfs") == 0) {
    if (g->num_vertices == 0) {
      emit_graph_frame(tc, g, "error", "Graph is empty: add at least one vertex before running BFS.",
                       NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }
    char start_lbl[16];
    int start = 0;
    if (json_get_string(payload_json, "start", start_lbl, sizeof(start_lbl))) {
      trim_label(start_lbl);
      if (start_lbl[0] != '\0') {
        start = find_vertex(g, start_lbl);
        if (start == -1) {
          snprintf(msg, sizeof(msg), "Start vertex '%s' not found.", start_lbl);
          emit_graph_frame(tc, g, "error", msg, NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
          return;
        }
      }
    }

    bool visited[GRAPH_MAX_VERTICES] = {false};
    int queue[GRAPH_MAX_VERTICES] = {0};
    int q_head = 0, q_tail = 0;
    int vis_order[GRAPH_MAX_VERTICES] = {0};
    int vis_count = 0;

    visited[start] = true;
    queue[q_tail++] = start;
    vis_order[vis_count++] = start;

    snprintf(msg, sizeof(msg), "BFS Start: enqueued '%s' and marked visited.",
             g->vertices[start].label);
    emit_graph_frame(tc, g, "step", msg, &start, 1, NULL, 0, "BFS",
                     queue + q_head, q_tail - q_head, vis_order, vis_count);

    while (q_head < q_tail) {
      int u = queue[q_head++];
      snprintf(msg, sizeof(msg), "Dequeued '%s' from BFS Queue; exploring neighbors.",
               g->vertices[u].label);
      emit_graph_frame(tc, g, "step", msg, &u, 1, NULL, 0, "BFS",
                       queue + q_head, q_tail - q_head, vis_order, vis_count);

      for (int v = 0; v < g->num_vertices; ++v) {
        if (g->adj[u][v] && !visited[v]) {
          visited[v] = true;
          queue[q_tail++] = v;
          vis_order[vis_count++] = v;
          snprintf(msg, sizeof(msg), "Discovered unvisited neighbor '%s' from '%s' -> enqueued.",
                   g->vertices[v].label, g->vertices[u].label);
          emit_graph_frame(tc, g, "step", msg, &u, 1, &v, 1, "BFS",
                           queue + q_head, q_tail - q_head, vis_order, vis_count);
        }
      }
    }

    snprintf(msg, sizeof(msg), "BFS Complete! Visited %d vertex/vertices.", vis_count);
    emit_graph_frame(tc, g, "done", msg, NULL, 0, NULL, 0, "BFS",
                     NULL, 0, vis_order, vis_count);
    return;
  }

  if (strcmp(action, "dfs") == 0) {
    if (g->num_vertices == 0) {
      emit_graph_frame(tc, g, "error", "Graph is empty: add at least one vertex before running DFS.",
                       NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
      return;
    }
    char start_lbl[16];
    int start = 0;
    if (json_get_string(payload_json, "start", start_lbl, sizeof(start_lbl))) {
      trim_label(start_lbl);
      if (start_lbl[0] != '\0') {
        start = find_vertex(g, start_lbl);
        if (start == -1) {
          snprintf(msg, sizeof(msg), "Start vertex '%s' not found.", start_lbl);
          emit_graph_frame(tc, g, "error", msg, NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
          return;
        }
      }
    }

    bool visited[GRAPH_MAX_VERTICES] = {false};
    int stack[GRAPH_MAX_VERTICES * GRAPH_MAX_VERTICES] = {0};
    int sp = 0;
    int vis_order[GRAPH_MAX_VERTICES] = {0};
    int vis_count = 0;

    stack[sp++] = start;
    snprintf(msg, sizeof(msg), "DFS Start: pushed '%s' onto DFS Stack.",
             g->vertices[start].label);
    emit_graph_frame(tc, g, "step", msg, &start, 1, NULL, 0, "DFS",
                     stack, sp, vis_order, vis_count);

    while (sp > 0) {
      int u = stack[--sp];
      if (visited[u]) {
        continue;
      }
      visited[u] = true;
      vis_order[vis_count++] = u;

      snprintf(msg, sizeof(msg), "Popped '%s' from DFS Stack and marked visited.",
               g->vertices[u].label);
      emit_graph_frame(tc, g, "step", msg, &u, 1, NULL, 0, "DFS",
                       stack, sp, vis_order, vis_count);

      for (int v = g->num_vertices - 1; v >= 0; --v) {
        if (g->adj[u][v] && !visited[v]) {
          stack[sp++] = v;
          snprintf(msg, sizeof(msg), "Pushed unvisited neighbor '%s' onto DFS Stack.",
                   g->vertices[v].label);
          emit_graph_frame(tc, g, "step", msg, &u, 1, &v, 1, "DFS",
                           stack, sp, vis_order, vis_count);
        }
      }
    }

    snprintf(msg, sizeof(msg), "DFS Complete! Visited %d vertex/vertices.", vis_count);
    emit_graph_frame(tc, g, "done", msg, NULL, 0, NULL, 0, "DFS",
                     NULL, 0, vis_order, vis_count);
    return;
  }

  emit_graph_frame(tc, g, "error", "Unknown Graph action.", NULL, 0, NULL, 0, NULL, NULL, 0, NULL, 0);
}
