import type { SolveResponse } from '@/models/SolveResponse';

interface ResultsSummaryProps {
  data: SolveResponse;
  isAutoTune: boolean;
}

export function ResultsSummary({ data, isAutoTune }: ResultsSummaryProps) {
  const { seidel, gauss, comparison } = data;
  const runs = seidel.runs;
  const fastest = runs.length
    ? runs.reduce((best, r) => (r.time_ms < best.time_ms ? r : best), runs[0])
    : null;
  const speedupVsGauss = fastest ? gauss.time_ms / fastest.time_ms : null;

  return (
    <section className="rounded-xl border border-slate-700 bg-slate-800/50 p-4">
      <h2 className="text-sm font-semibold uppercase tracking-wider text-slate-400">
        Сводка
      </h2>
      <div className="mt-3 grid grid-cols-1 gap-3 sm:grid-cols-2 lg:auto-cols-fr lg:grid-flow-col">
        {isAutoTune && (
          <div className="rounded-lg bg-slate-700/50 p-3">
            <span className="text-xs text-slate-500">Лучшее число потоков</span>
            <p className="font-mono text-lg font-medium text-cyan-400">
              {seidel.best_threads}
            </p>
          </div>
        )}
        <div className="rounded-lg bg-slate-700/50 p-3">
          <span className="text-xs text-slate-500">Всего запусков</span>
          <p className="font-mono text-lg font-medium text-slate-200">
            {runs.length}
          </p>
        </div>
        <div className="rounded-lg bg-slate-700/50 p-3">
          <span className="text-xs text-slate-500">Минимальное время</span>
          <p className="font-mono text-lg font-medium text-slate-200">
            {fastest ? `${fastest.time_ms.toFixed(2)} мс` : '—'}
          </p>
        </div>
        <div className="rounded-lg bg-slate-700/50 p-3">
          <span className="text-xs text-slate-500">Время эталона (Гаусс)</span>
          <p className="font-mono text-lg font-medium text-slate-200">
            {gauss.time_ms.toFixed(2)} мс
          </p>
        </div>
        {speedupVsGauss !== null && (
          <div className="rounded-lg bg-slate-700/50 p-3">
            <span className="text-xs text-slate-500">Ускорение относительно Гаусса</span>
            <p className="font-mono text-lg font-medium text-slate-200">
              {speedupVsGauss.toFixed(2)}×
            </p>
          </div>
        )}
      </div>
    </section>
  );
}
