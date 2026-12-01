import { useCallback, useEffect, useRef, useState } from 'react';
import type {
  AllStates,
  CServerMessage,
  ModuleId,
  TraceFrame,
} from '../types/dsa';
import { EMPTY_INITIAL_STATES } from '../utils/dsaMetadata';

export interface ActiveTraceMeta {
  stepIndex: number;
  totalSteps: number;
  status: TraceFrame['status'] | 'idle';
  narration: string;
  activeIds: number[];
  secondaryIds: number[];
  stackEvent?: 'OVERFLOW' | 'UNDERFLOW';
  pointers?: TraceFrame['pointers'];
  aux?: TraceFrame['aux'];
  traversal?: TraceFrame['traversal'];
}

const IDLE_TRACE: ActiveTraceMeta = {
  stepIndex: 0,
  totalSteps: 0,
  status: 'idle',
  narration: 'Ready — execute an operation to view step-by-step C memory traces.',
  activeIds: [],
  secondaryIds: [],
};

export function useCBackend(speed: number) {
  const [states, setStates] = useState<AllStates>(EMPTY_INITIAL_STATES);
  const [connected, setConnected] = useState(false);
  const [isAnimating, setIsAnimating] = useState(false);
  const [traceMeta, setTraceMeta] = useState<ActiveTraceMeta>(IDLE_TRACE);

  const wsRef = useRef<WebSocket | null>(null);
  const timersRef = useRef<number[]>([]);
  const speedRef = useRef(speed);
  const reconnectTimerRef = useRef<number | null>(null);
  const unmountedRef = useRef(false);

  useEffect(() => {
    speedRef.current = speed;
  }, [speed]);

  const cancelAnimation = useCallback(() => {
    for (const id of timersRef.current) {
      window.clearTimeout(id);
    }
    timersRef.current = [];
    setIsAnimating(false);
  }, []);

  const playTrace = useCallback(
    (module: ModuleId, action: string, frames: TraceFrame[], finalState: AllStates[ModuleId]) => {
      cancelAnimation();

      if (action === 'clear' || action === 'snapshot') {
        setStates((prev) => ({ ...prev, [module]: finalState }));
        const last = frames[frames.length - 1];
        setTraceMeta(
          action === 'clear'
            ? {
                ...IDLE_TRACE,
                status: 'done',
                narration: last?.narration ?? 'Cleared data structure.',
              }
            : IDLE_TRACE
        );
        return;
      }

      if (!frames || frames.length === 0) {
        setStates((prev) => ({ ...prev, [module]: finalState }));
        return;
      }

      setIsAnimating(true);

      const stepThrough = (idx: number) => {
        if (unmountedRef.current || idx >= frames.length) {
          setIsAnimating(false);
          return;
        }
        const f = frames[idx];
        setStates((prev) => ({
          ...prev,
          [module]: f.state as AllStates[ModuleId],
        }));
        setTraceMeta({
          stepIndex: idx + 1,
          totalSteps: frames.length,
          status: f.status,
          narration: f.narration,
          activeIds: f.activeIds ?? [],
          secondaryIds: f.secondaryIds ?? [],
          stackEvent: f.stackEvent,
          pointers: f.pointers,
          aux: f.aux,
          traversal: f.traversal,
        });

        if (idx + 1 >= frames.length) {
          const endTimer = window.setTimeout(() => {
            setIsAnimating(false);
          }, Math.round(450 / Math.max(0.5, speedRef.current)));
          timersRef.current.push(endTimer);
          return;
        }

        const baseDelayMs = 680;
        const delay = Math.max(180, Math.round(baseDelayMs / Math.max(0.5, speedRef.current)));
        const tid = window.setTimeout(() => stepThrough(idx + 1), delay);
        timersRef.current.push(tid);
      };

      stepThrough(0);
    },
    [cancelAnimation]
  );

  const connect = useCallback(() => {
    if (unmountedRef.current) return;
    const proto = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
    const wsUrl = `${proto}//${window.location.host}/ws`;
    const ws = new WebSocket(wsUrl);
    wsRef.current = ws;

    ws.onopen = () => {
      if (unmountedRef.current) {
        ws.close();
        return;
      }
      setConnected(true);
    };

    ws.onmessage = (event) => {
      try {
        const msg = JSON.parse(String(event.data)) as CServerMessage;
        if (msg.type === 'init') {
          cancelAnimation();
          setStates(msg.states);
          setTraceMeta(IDLE_TRACE);
        } else if (msg.type === 'trace') {
          playTrace(msg.module, msg.action, msg.frames, msg.state);
        }
      } catch (err) {
        console.error('Failed to parse C WebSocket payload:', err);
      }
    };

    ws.onclose = () => {
      setConnected(false);
      if (!unmountedRef.current) {
        reconnectTimerRef.current = window.setTimeout(() => {
          connect();
        }, 1200);
      }
    };

    ws.onerror = () => {
      ws.close();
    };
  }, [cancelAnimation, playTrace]);

  useEffect(() => {
    unmountedRef.current = false;
    connect();
    return () => {
      unmountedRef.current = true;
      cancelAnimation();
      if (reconnectTimerRef.current !== null) {
        window.clearTimeout(reconnectTimerRef.current);
      }
      wsRef.current?.close();
    };
  }, [cancelAnimation, connect]);

  const sendCommand = useCallback(
    (module: ModuleId, action: string, params: Record<string, string | number> = {}) => {
      const payload = {
        module,
        action,
        requestId: `${module}-${Date.now()}`,
        ...params,
      };
      const ws = wsRef.current;
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify(payload));
        return;
      }

      /* HTTP fallback only if WebSocket is momentarily reconnecting */
      fetch('/api/command', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(payload),
      })
        .then((r) => r.json())
        .then((msg: CServerMessage) => {
          if (msg.type === 'trace') {
            playTrace(msg.module, msg.action, msg.frames, msg.state);
          }
        })
        .catch(() => {
          setTraceMeta({
            ...IDLE_TRACE,
            status: 'error',
            narration: 'Connection to C backend lost. Retrying WebSocket...',
          });
        });
    },
    [playTrace]
  );

  const resetTraceBanner = useCallback(() => {
    cancelAnimation();
    setTraceMeta(IDLE_TRACE);
  }, [cancelAnimation]);

  return {
    states,
    connected,
    isAnimating,
    traceMeta,
    sendCommand,
    resetTraceBanner,
  };
}
