import { useEffect, useMemo, useState } from 'react';
import { HomeDashboard } from './components/HomeDashboard';
import { WorkspaceShell } from './components/WorkspaceShell';
import { ArrayVisualizer } from './components/visualizers/ArrayVisualizer';
import { BstVisualizer } from './components/visualizers/BstVisualizer';
import { CircularQueueVisualizer } from './components/visualizers/CircularQueueVisualizer';
import { DoublyLinkedListVisualizer } from './components/visualizers/DoublyLinkedListVisualizer';
import { GraphVisualizer } from './components/visualizers/GraphVisualizer';
import { InfixVisualizer } from './components/visualizers/InfixVisualizer';
import { LinkedListVisualizer } from './components/visualizers/LinkedListVisualizer';
import { PriorityQueueVisualizer } from './components/visualizers/PriorityQueueVisualizer';
import { QueueVisualizer } from './components/visualizers/QueueVisualizer';
import { StackVisualizer } from './components/visualizers/StackVisualizer';
import { useCBackend } from './hooks/useCBackend';
import type { ModuleId } from './types/dsa';
import { getModuleById } from './utils/dsaMetadata';

export default function App() {
  const [isDark, setIsDark] = useState(true);
  const [activeModule, setActiveModule] = useState<ModuleId | null>(null);
  const [speed, setSpeed] = useState(1.0);

  const { states, isAnimating, traceMeta, sendCommand, resetTraceBanner } =
    useCBackend(speed);

  useEffect(() => {
    const root = document.documentElement;
    if (isDark) {
      root.classList.add('dark');
    } else {
      root.classList.remove('dark');
    }
  }, [isDark]);

  const handleOpenModule = (id: ModuleId) => {
    resetTraceBanner();
    /* Enforce 100% empty initial state whenever a user opens any visualizer page */
    sendCommand(id, 'clear');
    setActiveModule(id);
  };

  const handleBack = () => {
    if (activeModule) {
      sendCommand(activeModule, 'clear');
    }
    resetTraceBanner();
    setActiveModule(null);
  };

  const memorySummary = useMemo(() => {
    if (!activeModule) return '';
    switch (activeModule) {
      case 'queue':
        return `size = ${states.queue.size}, front = ${states.queue.front}, rear = ${states.queue.rear}`;
      case 'circular_queue':
        return `size = ${states.circular_queue.size} / ${states.circular_queue.capacity}, front = ${states.circular_queue.front}, rear = ${states.circular_queue.rear}`;
      case 'priority_queue':
        return `size = ${states.priority_queue.size} / ${states.priority_queue.capacity}`;
      case 'stack':
        return `top = ${states.stack.top}, size = ${states.stack.size} / ${states.stack.capacity}`;
      case 'linked_list':
        return `head = ${states.linked_list.headAddr}, size = ${states.linked_list.size}`;
      case 'doubly_linked_list':
        return `head = ${states.doubly_linked_list.headAddr}, tail = ${states.doubly_linked_list.tailAddr}, size = ${states.doubly_linked_list.size}`;
      case 'array':
        return `length = ${states.array.length} / ${states.array.capacity}`;
      case 'graph':
        return `vertices = ${states.graph.numVertices}, edges = ${states.graph.numEdges}`;
      case 'bst':
        return `root = ${states.bst.rootId === null ? 'NULL' : `#${states.bst.rootId}`}, size = ${states.bst.size}`;
      case 'infix':
        return `stack_size = ${states.infix.stack.length}, postfix_len = ${states.infix.postfix.length}`;
    }
  }, [activeModule, states]);

  if (!activeModule) {
    return (
      <HomeDashboard
        isDark={isDark}
        onToggleTheme={() => setIsDark((d) => !d)}
        onSelectModule={handleOpenModule}
      />
    );
  }

  const moduleDef = getModuleById(activeModule);
  const dispatch = (action: string, params?: Record<string, string | number>) =>
    sendCommand(activeModule, action, params);

  return (
    <WorkspaceShell
      moduleDef={moduleDef}
      isDark={isDark}
      speed={speed}
      onSpeedChange={setSpeed}
      onToggleTheme={() => setIsDark((d) => !d)}
      onBack={handleBack}
      memorySummary={memorySummary}
      traceMeta={traceMeta}
    >
      {activeModule === 'queue' && (
        <QueueVisualizer
          state={states.queue}
          traceMeta={traceMeta}
          isAnimating={isAnimating}
          onCommand={dispatch}
        />
      )}
      {activeModule === 'circular_queue' && (
        <CircularQueueVisualizer
          state={states.circular_queue}
          traceMeta={traceMeta}
          isAnimating={isAnimating}
          onCommand={dispatch}
        />
      )}
      {activeModule === 'priority_queue' && (
        <PriorityQueueVisualizer
          state={states.priority_queue}
          traceMeta={traceMeta}
          isAnimating={isAnimating}
          onCommand={dispatch}
        />
      )}
      {activeModule === 'stack' && (
        <StackVisualizer
          state={states.stack}
          traceMeta={traceMeta}
          isAnimating={isAnimating}
          onCommand={dispatch}
        />
      )}
      {activeModule === 'linked_list' && (
        <LinkedListVisualizer
          state={states.linked_list}
          traceMeta={traceMeta}
          isAnimating={isAnimating}
          onCommand={dispatch}
        />
      )}
      {activeModule === 'doubly_linked_list' && (
        <DoublyLinkedListVisualizer
          state={states.doubly_linked_list}
          traceMeta={traceMeta}
          isAnimating={isAnimating}
          onCommand={dispatch}
        />
      )}
      {activeModule === 'array' && (
        <ArrayVisualizer
          state={states.array}
          traceMeta={traceMeta}
          isAnimating={isAnimating}
          onCommand={dispatch}
        />
      )}
      {activeModule === 'graph' && (
        <GraphVisualizer
          state={states.graph}
          traceMeta={traceMeta}
          isAnimating={isAnimating}
          onCommand={dispatch}
        />
      )}
      {activeModule === 'bst' && (
        <BstVisualizer
          state={states.bst}
          traceMeta={traceMeta}
          isAnimating={isAnimating}
          onCommand={dispatch}
        />
      )}
      {activeModule === 'infix' && (
        <InfixVisualizer
          state={states.infix}
          traceMeta={traceMeta}
          isAnimating={isAnimating}
          onCommand={dispatch}
        />
      )}
    </WorkspaceShell>
  );
}
