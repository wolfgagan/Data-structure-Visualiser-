#define _POSIX_C_SOURCE 200809L
#include "dsa.h"

#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>

#define MAX_CLIENTS 64
#define WS_GUID "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"

/* ---------------- Minimal SHA-1 & Base64 for RFC 6455 ---------------- */

typedef struct {
  uint32_t state[5];
  uint64_t count;
  uint8_t buffer[64];
} SHA1Ctx;

static uint32_t rotl32(uint32_t v, int bits) {
  return (v << bits) | (v >> (32 - bits));
}

static void sha1_transform(uint32_t state[5], const uint8_t block[64]) {
  uint32_t w[80];
  for (int i = 0; i < 16; ++i) {
    w[i] = ((uint32_t)block[i * 4] << 24) |
           ((uint32_t)block[i * 4 + 1] << 16) |
           ((uint32_t)block[i * 4 + 2] << 8) |
           ((uint32_t)block[i * 4 + 3]);
  }
  for (int i = 16; i < 80; ++i) {
    w[i] = rotl32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
  }
  uint32_t a = state[0], b = state[1], c = state[2], d = state[3], e = state[4];
  for (int i = 0; i < 80; ++i) {
    uint32_t f, k;
    if (i < 20) {
      f = (b & c) | ((~b) & d);
      k = 0x5A827999u;
    } else if (i < 40) {
      f = b ^ c ^ d;
      k = 0x6ED9EBA1u;
    } else if (i < 60) {
      f = (b & c) | (b & d) | (c & d);
      k = 0x8F1BBCDCu;
    } else {
      f = b ^ c ^ d;
      k = 0xCA62C1D6u;
    }
    uint32_t temp = rotl32(a, 5) + f + e + k + w[i];
    e = d;
    d = c;
    c = rotl32(b, 30);
    b = a;
    a = temp;
  }
  state[0] += a;
  state[1] += b;
  state[2] += c;
  state[3] += d;
  state[4] += e;
}

static void sha1_init(SHA1Ctx *ctx) {
  ctx->state[0] = 0x67452301u;
  ctx->state[1] = 0xEFCDAB89u;
  ctx->state[2] = 0x98BADCFEu;
  ctx->state[3] = 0x10325476u;
  ctx->state[4] = 0xC3D2E1F0u;
  ctx->count = 0;
}

static void sha1_update(SHA1Ctx *ctx, const uint8_t *data, size_t len) {
  size_t idx = (size_t)(ctx->count & 63u);
  ctx->count += len;
  size_t i = 0;
  if (idx > 0 && idx + len >= 64) {
    memcpy(ctx->buffer + idx, data, 64 - idx);
    sha1_transform(ctx->state, ctx->buffer);
    i = 64 - idx;
    idx = 0;
  }
  while (i + 64 <= len) {
    sha1_transform(ctx->state, data + i);
    i += 64;
  }
  if (i < len) {
    memcpy(ctx->buffer + idx, data + i, len - i);
  }
}

static void sha1_final(SHA1Ctx *ctx, uint8_t digest[20]) {
  uint64_t total_bits = ctx->count * 8u;
  uint8_t pad = 0x80u;
  sha1_update(ctx, &pad, 1);
  uint8_t zero = 0x00u;
  while ((ctx->count & 63u) != 56u) {
    sha1_update(ctx, &zero, 1);
  }
  uint8_t len_be[8];
  for (int i = 0; i < 8; ++i) {
    len_be[i] = (uint8_t)((total_bits >> ((7 - i) * 8)) & 0xFFu);
  }
  sha1_update(ctx, len_be, 8);
  for (int i = 0; i < 5; ++i) {
    digest[i * 4] = (uint8_t)((ctx->state[i] >> 24) & 0xFFu);
    digest[i * 4 + 1] = (uint8_t)((ctx->state[i] >> 16) & 0xFFu);
    digest[i * 4 + 2] = (uint8_t)((ctx->state[i] >> 8) & 0xFFu);
    digest[i * 4 + 3] = (uint8_t)(ctx->state[i] & 0xFFu);
  }
}

static void base64_encode(const uint8_t *in, size_t len, char *out) {
  static const char tbl[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t j = 0;
  for (size_t i = 0; i < len; i += 3) {
    uint32_t octet_a = in[i];
    uint32_t octet_b = (i + 1 < len) ? in[i + 1] : 0;
    uint32_t octet_c = (i + 2 < len) ? in[i + 2] : 0;
    uint32_t triple = (octet_a << 16) | (octet_b << 8) | octet_c;
    out[j++] = tbl[(triple >> 18) & 0x3Fu];
    out[j++] = tbl[(triple >> 12) & 0x3Fu];
    out[j++] = (i + 1 < len) ? tbl[(triple >> 6) & 0x3Fu] : '=';
    out[j++] = (i + 2 < len) ? tbl[triple & 0x3Fu] : '=';
  }
  out[j] = '\0';
}

/* ---------------- Client Connection State ---------------- */

typedef struct {
  int fd;
  bool is_ws;
  uint8_t *rx_buf;
  size_t rx_len;
  size_t rx_cap;
  DSASession session;
} ClientConn;

static ClientConn g_clients[MAX_CLIENTS];
static DSASession g_http_session;
static volatile sig_atomic_t g_running = 1;

static void handle_sigint(int sig) {
  (void)sig;
  g_running = 0;
}

static bool send_all(int fd, const void *buf, size_t len) {
  const uint8_t *p = (const uint8_t *)buf;
  size_t sent = 0;
  while (sent < len) {
    ssize_t n = send(fd, p + sent, len - sent, MSG_NOSIGNAL);
    if (n < 0) {
      if (errno == EINTR) continue;
      if (errno == EAGAIN || errno == EWOULDBLOCK) {
        struct pollfd pfd = { .fd = fd, .events = POLLOUT, .revents = 0 };
        if (poll(&pfd, 1, 2000) <= 0) return false;
        continue;
      }
      return false;
    }
    sent += (size_t)n;
  }
  return true;
}

static bool ws_send_frame(int fd, uint8_t opcode, const uint8_t *payload, size_t len) {
  uint8_t header[10];
  size_t hlen = 0;
  header[0] = (uint8_t)(0x80u | (opcode & 0x0Fu));
  if (len < 126u) {
    header[1] = (uint8_t)len;
    hlen = 2;
  } else if (len <= 0xFFFFu) {
    header[1] = 126u;
    header[2] = (uint8_t)((len >> 8) & 0xFFu);
    header[3] = (uint8_t)(len & 0xFFu);
    hlen = 4;
  } else {
    header[1] = 127u;
    uint64_t l64 = (uint64_t)len;
    for (int i = 0; i < 8; ++i) {
      header[2 + i] = (uint8_t)((l64 >> ((7 - i) * 8)) & 0xFFu);
    }
    hlen = 10;
  }
  if (!send_all(fd, header, hlen)) return false;
  if (len > 0 && !send_all(fd, payload, len)) return false;
  return true;
}

static bool ws_send_text(int fd, const char *text, size_t len) {
  return ws_send_frame(fd, 0x01u, (const uint8_t *)text, len);
}

static void close_client(ClientConn *c) {
  if (c->fd >= 0) {
    close(c->fd);
    c->fd = -1;
  }
  free(c->rx_buf);
  c->rx_buf = NULL;
  c->rx_len = 0;
  c->rx_cap = 0;
  c->is_ws = false;
  dsa_session_free(&c->session);
}

static const char *find_header_ci(const char *headers, const char *name, char *out, size_t out_cap) {
  size_t nlen = strlen(name);
  const char *line = headers;
  while (line && *line) {
    const char *eol = strstr(line, "\r\n");
    if (!eol) break;
    if (eol == line) break;
    if ((size_t)(eol - line) > nlen + 1 && line[nlen] == ':') {
      bool match = true;
      for (size_t i = 0; i < nlen; ++i) {
        if (tolower((unsigned char)line[i]) != tolower((unsigned char)name[i])) {
          match = false;
          break;
        }
      }
      if (match) {
        const char *val = line + nlen + 1;
        while (val < eol && (*val == ' ' || *val == '\t')) val++;
        size_t vlen = (size_t)(eol - val);
        if (vlen >= out_cap) vlen = out_cap - 1;
        memcpy(out, val, vlen);
        out[vlen] = '\0';
        return out;
      }
    }
    line = eol + 2;
  }
  return NULL;
}

static void send_http_json(int fd, int status_code, const char *status_text, const char *body) {
  size_t blen = strlen(body);
  char hdr[512];
  int hlen = snprintf(
      hdr, sizeof(hdr),
      "HTTP/1.1 %d %s\r\n"
      "Content-Type: application/json\r\n"
      "Access-Control-Allow-Origin: *\r\n"
      "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
      "Access-Control-Allow-Headers: Content-Type\r\n"
      "Content-Length: %zu\r\n"
      "Connection: close\r\n\r\n",
      status_code, status_text, blen);
  if (hlen > 0) {
    send_all(fd, hdr, (size_t)hlen);
    send_all(fd, body, blen);
  }
}

/* Returns: 1 = stay open (upgraded to WS), 0 = close HTTP conn, -1 = need more bytes */
static int handle_http_request(ClientConn *c) {
  const char *buf = (const char *)c->rx_buf;
  const char *hdr_end = NULL;
  for (size_t i = 0; i + 3 < c->rx_len; ++i) {
    if (buf[i] == '\r' && buf[i + 1] == '\n' && buf[i + 2] == '\r' && buf[i + 3] == '\n') {
      hdr_end = buf + i;
      break;
    }
  }
  if (!hdr_end) {
    return -1;
  }

  size_t hdr_bytes = (size_t)(hdr_end - buf) + 4;
  char headers[8192];
  size_t copy_hdr = hdr_bytes < sizeof(headers) - 1 ? hdr_bytes : sizeof(headers) - 1;
  memcpy(headers, buf, copy_hdr);
  headers[copy_hdr] = '\0';

  char method[16] = {0};
  char path[256] = {0};
  sscanf(headers, "%15s %255s", method, path);

  char upgrade[64] = {0};
  char ws_key[128] = {0};
  if (find_header_ci(headers, "Upgrade", upgrade, sizeof(upgrade)) &&
      strcasecmp(upgrade, "websocket") == 0 &&
      find_header_ci(headers, "Sec-WebSocket-Key", ws_key, sizeof(ws_key))) {
    char combined[256];
    snprintf(combined, sizeof(combined), "%s%s", ws_key, WS_GUID);
    uint8_t digest[20];
    SHA1Ctx sha;
    sha1_init(&sha);
    sha1_update(&sha, (const uint8_t *)combined, strlen(combined));
    sha1_final(&sha, digest);

    char accept_b64[64];
    base64_encode(digest, 20, accept_b64);

    char resp[512];
    int rlen = snprintf(
        resp, sizeof(resp),
        "HTTP/1.1 101 Switching Protocols\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Accept: %s\r\n\r\n",
        accept_b64);
    if (rlen <= 0 || !send_all(c->fd, resp, (size_t)rlen)) {
      return 0;
    }

    size_t rem = c->rx_len - hdr_bytes;
    if (rem > 0) {
      memmove(c->rx_buf, c->rx_buf + hdr_bytes, rem);
    }
    c->rx_len = rem;
    c->is_ws = true;

    /* Send initial 100% empty snapshots immediately upon WebSocket connect */
    StrBuf init_msg;
    sb_init(&init_msg);
    dsa_session_dispatch(&c->session, "{\"module\":\"all\",\"action\":\"init\"}", &init_msg);
    ws_send_text(c->fd, init_msg.data, init_msg.len);
    sb_free(&init_msg);
    return 1;
  }

  if (strcmp(method, "OPTIONS") == 0) {
    send_http_json(c->fd, 204, "No Content", "");
    return 0;
  }

  if (strcmp(method, "GET") == 0 && strcmp(path, "/api/health") == 0) {
    send_http_json(c->fd, 200, "OK", "{\"status\":\"ok\",\"engine\":\"pure-c11\"}");
    return 0;
  }

  char cl_str[32] = {0};
  size_t content_len = 0;
  if (find_header_ci(headers, "Content-Length", cl_str, sizeof(cl_str))) {
    content_len = (size_t)strtoul(cl_str, NULL, 10);
  }
  if (c->rx_len < hdr_bytes + content_len) {
    return -1;
  }

  if (strcmp(method, "POST") == 0 && strcmp(path, "/api/command") == 0) {
    char *body = (char *)malloc(content_len + 1);
    if (!body) {
      send_http_json(c->fd, 500, "Internal Server Error", "{\"error\":\"oom\"}");
      return 0;
    }
    memcpy(body, c->rx_buf + hdr_bytes, content_len);
    body[content_len] = '\0';

    StrBuf out;
    sb_init(&out);
    dsa_session_dispatch(&g_http_session, body, &out);
    send_http_json(c->fd, 200, "OK", out.data);
    sb_free(&out);
    free(body);
    return 0;
  }

  send_http_json(c->fd, 404, "Not Found", "{\"error\":\"not_found\"}");
  return 0;
}

/* Process as many complete WebSocket frames as present in rx_buf. Returns false to close. */
static bool handle_ws_frames(ClientConn *c) {
  while (c->rx_len >= 2) {
    uint8_t b0 = c->rx_buf[0];
    uint8_t b1 = c->rx_buf[1];
    uint8_t opcode = (uint8_t)(b0 & 0x0Fu);
    bool masked = (b1 & 0x80u) != 0;
    uint64_t plen = (uint64_t)(b1 & 0x7Fu);
    size_t pos = 2;

    if (plen == 126u) {
      if (c->rx_len < pos + 2) return true;
      plen = ((uint64_t)c->rx_buf[pos] << 8) | (uint64_t)c->rx_buf[pos + 1];
      pos += 2;
    } else if (plen == 127u) {
      if (c->rx_len < pos + 8) return true;
      plen = 0;
      for (int i = 0; i < 8; ++i) {
        plen = (plen << 8) | (uint64_t)c->rx_buf[pos + i];
      }
      pos += 8;
    }

    if (plen > 1048576u) {
      return false;
    }

    uint8_t mask[4] = {0, 0, 0, 0};
    if (masked) {
      if (c->rx_len < pos + 4) return true;
      memcpy(mask, c->rx_buf + pos, 4);
      pos += 4;
    }

    if (c->rx_len < pos + plen) {
      return true;
    }

    char *payload = (char *)malloc((size_t)plen + 1);
    if (!payload) return false;
    memcpy(payload, c->rx_buf + pos, (size_t)plen);
    if (masked) {
      for (size_t i = 0; i < (size_t)plen; ++i) {
        payload[i] = (char)((uint8_t)payload[i] ^ mask[i % 4]);
      }
    }
    payload[plen] = '\0';

    size_t consumed = pos + (size_t)plen;
    size_t rem = c->rx_len - consumed;
    if (rem > 0) {
      memmove(c->rx_buf, c->rx_buf + consumed, rem);
    }
    c->rx_len = rem;

    if (opcode == 0x08u) {
      ws_send_frame(c->fd, 0x08u, NULL, 0);
      free(payload);
      return false;
    } else if (opcode == 0x09u) {
      ws_send_frame(c->fd, 0x0Au, (const uint8_t *)payload, (size_t)plen);
    } else if (opcode == 0x01u || opcode == 0x00u) {
      StrBuf resp;
      sb_init(&resp);
      dsa_session_dispatch(&c->session, payload, &resp);
      bool ok = ws_send_text(c->fd, resp.data, resp.len);
      sb_free(&resp);
      if (!ok) {
        free(payload);
        return false;
      }
    }
    free(payload);
  }
  return true;
}

int main(int argc, char **argv) {
  int port = 18080;
  if (argc >= 2) {
    port = atoi(argv[1]);
    if (port <= 0) port = 18080;
  } else {
    const char *env_port = getenv("DSA_C_PORT");
    if (env_port && atoi(env_port) > 0) {
      port = atoi(env_port);
    }
  }

  signal(SIGINT, handle_sigint);
  signal(SIGTERM, handle_sigint);
  signal(SIGPIPE, SIG_IGN);

  for (int i = 0; i < MAX_CLIENTS; ++i) {
    g_clients[i].fd = -1;
    g_clients[i].rx_buf = NULL;
    g_clients[i].rx_len = 0;
    g_clients[i].rx_cap = 0;
    g_clients[i].is_ws = false;
  }
  dsa_session_init(&g_http_session);

  int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd < 0) {
    perror("socket");
    return 1;
  }

  int opt = 1;
  setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = htons((uint16_t)port);

  if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    perror("bind");
    close(listen_fd);
    return 1;
  }

  if (listen(listen_fd, 32) < 0) {
    perror("listen");
    close(listen_fd);
    return 1;
  }

  fprintf(stdout, "[C-DSA-Engine] Listening on 127.0.0.1:%d (HTTP + WebSocket RFC 6455)\n", port);
  fflush(stdout);

  while (g_running) {
    struct pollfd pfds[MAX_CLIENTS + 1];
    int map_idx[MAX_CLIENTS + 1];
    int nfds = 0;

    pfds[nfds].fd = listen_fd;
    pfds[nfds].events = POLLIN;
    pfds[nfds].revents = 0;
    map_idx[nfds] = -1;
    nfds++;

    for (int i = 0; i < MAX_CLIENTS; ++i) {
      if (g_clients[i].fd >= 0) {
        pfds[nfds].fd = g_clients[i].fd;
        pfds[nfds].events = POLLIN;
        pfds[nfds].revents = 0;
        map_idx[nfds] = i;
        nfds++;
      }
    }

    int ready = poll(pfds, (nfds_t)nfds, 250);
    if (ready < 0) {
      if (errno == EINTR) continue;
      break;
    }
    if (ready == 0) continue;

    if (pfds[0].revents & POLLIN) {
      int cfd = accept(listen_fd, NULL, NULL);
      if (cfd >= 0) {
        int flags = fcntl(cfd, F_GETFL, 0);
        if (flags >= 0) fcntl(cfd, F_SETFL, flags | O_NONBLOCK);

        int slot = -1;
        for (int i = 0; i < MAX_CLIENTS; ++i) {
          if (g_clients[i].fd < 0) {
            slot = i;
            break;
          }
        }
        if (slot < 0) {
          close(cfd);
        } else {
          g_clients[slot].fd = cfd;
          g_clients[slot].is_ws = false;
          g_clients[slot].rx_cap = 4096;
          g_clients[slot].rx_len = 0;
          g_clients[slot].rx_buf = (uint8_t *)malloc(g_clients[slot].rx_cap);
          dsa_session_init(&g_clients[slot].session);
        }
      }
    }

    for (int p = 1; p < nfds; ++p) {
      if (pfds[p].revents == 0) continue;
      int idx = map_idx[p];
      ClientConn *c = &g_clients[idx];

      if (pfds[p].revents & (POLLERR | POLLHUP | POLLNVAL)) {
        close_client(c);
        continue;
      }

      if (pfds[p].revents & POLLIN) {
        uint8_t tmp[4096];
        ssize_t n = recv(c->fd, tmp, sizeof(tmp), 0);
        if (n <= 0) {
          if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) continue;
          close_client(c);
          continue;
        }
        if (c->rx_len + (size_t)n > c->rx_cap) {
          size_t ncap = c->rx_cap * 2;
          while (ncap < c->rx_len + (size_t)n) ncap *= 2;
          if (ncap > 2097152u) {
            close_client(c);
            continue;
          }
          uint8_t *nbuf = (uint8_t *)realloc(c->rx_buf, ncap);
          if (!nbuf) {
            close_client(c);
            continue;
          }
          c->rx_buf = nbuf;
          c->rx_cap = ncap;
        }
        memcpy(c->rx_buf + c->rx_len, tmp, (size_t)n);
        c->rx_len += (size_t)n;

        if (!c->is_ws) {
          int res = handle_http_request(c);
          if (res == 0) {
            close_client(c);
          } else if (res == 1 && c->rx_len > 0) {
            if (!handle_ws_frames(c)) {
              close_client(c);
            }
          }
        } else {
          if (!handle_ws_frames(c)) {
            close_client(c);
          }
        }
      }
    }
  }

  for (int i = 0; i < MAX_CLIENTS; ++i) {
    close_client(&g_clients[i]);
  }
  dsa_session_free(&g_http_session);
  close(listen_fd);
  return 0;
}
