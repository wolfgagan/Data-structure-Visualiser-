# DSA Visualizer (Pure C11 Backend + Monochrome Web Frontend)

Strict Black & White monochrome Data Structure & Algorithm visualizer where all data structure state, dynamic memory (`malloc`/`free`), pointers, and step-by-step execution traces are computed in pure C11 (`backend/`) and streamed to the React UI over RFC 6455 WebSockets.

## Architecture

- **`backend/`**: Zero-dependency pure C11 modules (`queue.c`, `stack.c`, `linked_list.c`, `array.c`, `heap.c`, `graph.c`, `bst.c`, `infix_postfix.c`, `session.c`, `common.c`) and a POSIX HTTP + RFC 6455 WebSocket server (`server.c`) compiled with `-std=c11 -Wall -Wextra -Werror`.
- **`server.ts`**: Express + Vite server on port `3000` that launches `backend/dsa_server` on `127.0.0.1:8080` and proxies `/ws` WebSocket connections and `/api/*` directly to C.
- **`src/`**: React + Tailwind CSS strict monochrome frontend that sends user commands and animates the JSON step traces returned by C.

## Build & Run

```bash
# 1. Compile the pure C11 backend (zero warnings) and run C unit tests
make backend test

# 2. Launch both the C backend and web frontend together on http://localhost:3000
npm run dev
```

Or build and run in production mode:

```bash
make build
make start
```
