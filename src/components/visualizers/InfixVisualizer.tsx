import { useState } from 'react';
import type { ActiveTraceMeta } from '../../hooks/useCBackend';
import type { InfixState } from '../../types/dsa';
import { ControlButton, EmptyStage, MonoInput, StageFrame } from './StageControls';

interface InfixVisualizerProps {
  state: InfixState;
  traceMeta: ActiveTraceMeta;
  isAnimating: boolean;
  onCommand: (action: string, params?: Record<string, string | number>) => void;
}

export function InfixVisualizer({
  state,
  traceMeta,
  isAnimating,
  onCommand,
}: InfixVisualizerProps) {
  const [exprInput, setExprInput] = useState('');

  const handleConvert = () => {
    onCommand('convert', { expression: exprInput });
  };

  const handleClear = () => {
    setExprInput('');
    onCommand('clear');
  };

  return (
    <StageFrame
      controls={
        <>
          <MonoInput
            value={exprInput}
            onChange={setExprInput}
            placeholder="Enter infix e.g. (A+B)*C-D"
            ariaLabel="Infix expression"
            widthClass="w-64 sm:w-72"
            onEnter={handleConvert}
          />
          <ControlButton
            label="Convert"
            variant="primary"
            disabled={isAnimating}
            onClick={handleConvert}
          />
          <div className="ml-auto">
            <ControlButton label="[ Clear ]" onClick={handleClear} />
          </div>
        </>
      }
    >
      {state.tokens.length === 0 ? (
        <EmptyStage detail="Input empty · Operator Stack empty · Postfix output empty" />
      ) : (
        <div className="w-full max-w-[740px] flex flex-col gap-6">
          {/* Token Ribbon */}
          <div className="space-y-2">
            <div className="text-xs font-mono text-[var(--text-muted)]">
              Infix Input Tokens
            </div>
            <div className="flex items-center flex-wrap gap-1.5">
              {state.tokens.map((tok, idx) => {
                const isActive =
                  traceMeta.activeIds.includes(idx) || state.currentIndex === idx;
                return (
                  <div
                    key={`${idx}-${tok}`}
                    className={`w-10 h-10 border flex items-center justify-center font-mono text-sm transition-colors duration-150 ${
                      isActive
                        ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28] font-bold'
                        : 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-[var(--border-subtle)]'
                    }`}
                  >
                    {tok}
                  </div>
                );
              })}
            </div>
          </div>

          {/* Operator Stack & Postfix Output side by side */}
          <div className="grid grid-cols-1 md:grid-cols-[220px_1fr] gap-6 items-start">
            <div className="space-y-2">
              <div className="text-xs font-mono text-[var(--text-muted)]">
                Operator Stack
              </div>
              <div className="min-h-[180px] border-x-2 border-b-2 border-[var(--text-primary)] p-3 flex flex-col-reverse items-center gap-1.5">
                {state.stack.length === 0 ? (
                  <span className="text-xs font-mono text-[var(--text-muted)] my-auto">EMPTY</span>
                ) : (
                  state.stack.map((op, i) => (
                    <div
                      key={`${i}-${op}`}
                      className={`w-full h-9 border flex items-center justify-center font-mono text-sm ${
                        i === state.stack.length - 1
                          ? 'bg-[#00afb9] text-[#252422] border-[#00afb9] font-bold'
                          : 'bg-[var(--bg-surface)] text-[var(--text-primary)] border-[#00afb9]'
                      }`}
                    >
                      {op}
                    </div>
                  ))
                )}
              </div>
            </div>

            <div className="space-y-2">
              <div className="text-xs font-mono text-[var(--text-muted)]">
                Postfix Output
              </div>
              <div
                data-testid="postfix-output"
                className="min-h-[180px] border border-[var(--border-subtle)] bg-[var(--bg-surface)] p-4 flex flex-wrap items-start content-start gap-1.5 font-mono"
              >
                {state.postfix.length === 0 ? (
                  <span className="text-xs text-[var(--text-muted)]">Waiting for operands...</span>
                ) : (
                  state.postfix.split('').map((ch, idx) => (
                    <span
                      key={`${idx}-${ch}`}
                      className={`w-9 h-9 border flex items-center justify-center text-sm font-semibold ${
                        idx === state.postfix.length - 1
                          ? 'bg-[#eb5e28] text-[#252422] border-[#eb5e28] font-bold'
                          : 'border-[#00afb9] bg-[var(--bg-canvas)] text-[var(--text-primary)]'
                      }`}
                    >
                      {ch}
                    </span>
                  ))
                )}
              </div>
            </div>
          </div>
        </div>
      )}
    </StageFrame>
  );
}
