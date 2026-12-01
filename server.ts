import { spawn, spawnSync, type ChildProcess } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import net from 'node:net';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import express from 'express';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const PORT = Number(process.env.PORT || 3000);
const C_DIR = path.resolve(__dirname, 'backend');
const C_BIN = path.join(C_DIR, 'dsa_server');

let cPort = Number(process.env.DSA_C_PORT || 0);
let cProc: ChildProcess | null = null;
let shuttingDown = false;

function findFreePort(preferred = 18080): Promise<number> {
  return new Promise((resolve, reject) => {
    const tester = net.createServer();
    tester.once('error', () => {
      const ephemeral = net.createServer();
      ephemeral.once('error', reject);
      ephemeral.listen(0, '127.0.0.1', () => {
        const addr = ephemeral.address();
        const port = typeof addr === 'object' && addr ? addr.port : 18081;
        ephemeral.close(() => resolve(port));
      });
    });
    tester.listen(preferred, '127.0.0.1', () => {
      tester.close(() => resolve(preferred));
    });
  });
}

function ensureCBackendCompiled(): void {
  const needsBuild = !fs.existsSync(C_BIN);
  if (needsBuild) {
    const res = spawnSync('make', ['-C', C_DIR, 'all'], { stdio: 'inherit' });
    if (res.status !== 0) {
      throw new Error('Failed to compile pure C backend via Makefile.');
    }
  }
  try {
    fs.chmodSync(C_BIN, 0o755);
    fs.accessSync(C_BIN, fs.constants.X_OK);
  } catch {
    const res = spawnSync('make', ['-C', C_DIR, 'clean', 'all'], { stdio: 'inherit' });
    if (res.status !== 0) {
      throw new Error('Failed to rebuild pure C backend with executable permissions.');
    }
    fs.chmodSync(C_BIN, 0o755);
  }
}

function startCBackend(targetPort: number): void {
  ensureCBackendCompiled();
  cProc = spawn(C_BIN, [String(targetPort)], {
    cwd: C_DIR,
    stdio: ['ignore', 'pipe', 'pipe'],
  });

  cProc.on('error', (err) => {
    console.error('[server.ts] Failed to spawn C backend:', err);
  });
  cProc.stdout?.on('data', (chunk: Buffer) => {
    process.stdout.write(chunk.toString());
  });
  cProc.stderr?.on('data', (chunk: Buffer) => {
    process.stderr.write(chunk.toString());
  });
  cProc.on('exit', (code) => {
    if (!shuttingDown) {
      console.error(`[server.ts] C backend exited unexpectedly (code ${code}), restarting...`);
      setTimeout(() => {
        if (!shuttingDown) startCBackend(targetPort);
      }, 500);
    }
  });
}

function stopCBackend(): void {
  shuttingDown = true;
  if (cProc && !cProc.killed) {
    cProc.kill('SIGTERM');
  }
}

process.on('SIGINT', () => {
  stopCBackend();
  process.exit(0);
});
process.on('SIGTERM', () => {
  stopCBackend();
  process.exit(0);
});
process.on('exit', () => {
  stopCBackend();
});

async function waitForCServer(targetPort: number, timeoutMs = 5000): Promise<void> {
  const start = Date.now();
  while (Date.now() - start < timeoutMs) {
    try {
      const res = await fetch(`http://127.0.0.1:${targetPort}/api/health`);
      if (res.ok) {
        const body = await res.json();
        if (body && body.engine) return;
      }
    } catch {
      // C backend not listening yet
    }
    await new Promise((r) => setTimeout(r, 60));
  }
  throw new Error(`Timed out waiting for C backend on port ${targetPort}`);
}

async function main(): Promise<void> {
  if (!cPort) {
    cPort = await findFreePort(18080);
  }
  startCBackend(cPort);
  await waitForCServer(cPort);

  const app = express();
  app.use(express.json());

  app.get('/api/health', async (_req, res) => {
    try {
      const upstream = await fetch(`http://127.0.0.1:${cPort}/api/health`);
      const text = await upstream.text();
      res.status(upstream.status).type('application/json').send(text);
    } catch {
      res.status(502).json({ error: 'C backend unreachable' });
    }
  });

  app.post('/api/command', async (req, res) => {
    try {
      const upstream = await fetch(`http://127.0.0.1:${cPort}/api/command`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(req.body ?? {}),
      });
      const text = await upstream.text();
      res.status(upstream.status).type('application/json').send(text);
    } catch {
      res.status(502).json({ error: 'C backend unreachable' });
    }
  });

  const isProd = process.env.NODE_ENV === 'production';
  if (!isProd) {
    const { createServer: createViteServer } = await import('vite');
    const vite = await createViteServer({
      server: { middlewareMode: true },
      appType: 'spa',
    });
    app.use(vite.middlewares);
  } else {
    const distDir = path.resolve(__dirname, 'dist');
    app.use(express.static(distDir));
    app.get('*', (_req, res) => {
      res.sendFile(path.join(distDir, 'index.html'));
    });
  }

  const httpServer = http.createServer(app);

  /* Proxy RFC 6455 WebSocket upgrades on /ws directly to the pure C server */
  httpServer.on('upgrade', (req, clientSocket, head) => {
    const urlPath = (req.url || '').split('?')[0];
    if (urlPath !== '/ws') {
      clientSocket.destroy();
      return;
    }

    const cSocket = net.connect(cPort, '127.0.0.1', () => {
      let rawReq = `${req.method || 'GET'} ${req.url || '/ws'} HTTP/${req.httpVersion || '1.1'}\r\n`;
      for (let i = 0; i < req.rawHeaders.length; i += 2) {
        rawReq += `${req.rawHeaders[i]}: ${req.rawHeaders[i + 1]}\r\n`;
      }
      rawReq += '\r\n';
      cSocket.write(rawReq);
      if (head && head.length > 0) {
        cSocket.write(head);
      }
      clientSocket.pipe(cSocket);
      cSocket.pipe(clientSocket);
    });

    cSocket.on('error', () => {
      clientSocket.destroy();
    });
    clientSocket.on('error', () => {
      cSocket.destroy();
    });
  });

  httpServer.listen(PORT, '0.0.0.0', () => {
    console.log(`[server.ts] DSA Visualizer serving frontend + /ws C-bridge on http://0.0.0.0:${PORT}`);
  });
}

main().catch((err) => {
  console.error(err);
  stopCBackend();
  process.exit(1);
});
