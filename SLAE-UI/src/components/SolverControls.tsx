interface SolverControlsProps {
  onSolve: () => void;
  running: boolean;
  disabled: boolean;
}

export function SolverControls({ onSolve, running, disabled }: SolverControlsProps) {
  return (
    <section className="rounded-xl border border-slate-700 bg-slate-800/50 p-4">
      <h2 className="text-sm font-semibold uppercase tracking-wider text-slate-400">
        Запуск
      </h2>
      <div className="mt-3">
        <button
          type="button"
          onClick={onSolve}
          disabled={disabled || running}
          className="flex items-center gap-2 rounded-lg bg-cyan-600 px-4 py-2.5 font-medium text-white hover:bg-cyan-500 disabled:cursor-not-allowed disabled:opacity-50"
        >
          {running ? (
            <>
              <span className="inline-block h-4 w-4 animate-spin rounded-full border-2 border-white border-t-transparent" />
              Выполняется решение…
            </>
          ) : (
            'Решить систему'
          )}
        </button>
      </div>
    </section>
  );
}
