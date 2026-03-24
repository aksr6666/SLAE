import type { SolveResponse } from '@/models/SolveResponse';

interface ComparisonSectionProps {
  data: SolveResponse;
}

export function ComparisonSection({ data }: ComparisonSectionProps) {
  const { comparison } = data;
  const valid = comparison.solution_valid === 1;

  return (
    <section className="rounded-xl border border-slate-700 bg-slate-800/50 p-4">
      <h2 className="text-sm font-semibold uppercase tracking-wider text-slate-400">
        Сравнение (Зейдель и Гаусс)
      </h2>
      <div className="mt-3 flex flex-wrap items-center gap-4">
        <div className="flex items-center gap-2">
          <span
            className={`inline-block h-3 w-3 rounded-full ${
              valid ? 'bg-green-500' : 'bg-red-500'
            }`}
          />
          <span className="text-sm text-slate-300">
            {valid ? 'Решение совпадает с эталоном' : 'Решение не совпадает с эталоном'}
          </span>
        </div>
        <div className="text-sm">
          <span className="text-slate-500">Макс. различие: </span>
          <span className="font-mono text-slate-200">
            {comparison.max_difference < 1e-6 || comparison.max_difference >= 1e3
              ? comparison.max_difference.toExponential(4)
              : comparison.max_difference.toFixed(8)}
          </span>
        </div>
      </div>
    </section>
  );
}
