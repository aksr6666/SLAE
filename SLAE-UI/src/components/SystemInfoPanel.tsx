import type { SystemInfo } from '@/models/SystemInfo';

interface SystemInfoPanelProps {
  info: SystemInfo | null;
  loading: boolean;
  error: string | null;
}

export function SystemInfoPanel({ info, loading, error }: SystemInfoPanelProps) {
  if (loading) {
    return (
      <section className="rounded-xl border border-slate-700 bg-slate-800/50 p-4">
        <h2 className="text-sm font-semibold uppercase tracking-wider text-slate-400">
          Сведения о системе
        </h2>
        <div className="mt-2 flex items-center gap-2 text-slate-400">
          <span className="inline-block h-4 w-4 animate-spin rounded-full border-2 border-slate-500 border-t-cyan-400" />
          Загрузка…
        </div>
      </section>
    );
  }

  if (error) {
    return (
      <section className="rounded-xl border border-red-900/50 bg-red-950/30 p-4">
        <h2 className="text-sm font-semibold uppercase tracking-wider text-red-400">
          Сведения о системе
        </h2>
        <p className="mt-2 text-sm text-red-300">{error}</p>
      </section>
    );
  }

  if (!info) return null;

  return (
    <section className="rounded-xl border border-slate-700 bg-slate-800/50 p-4">
      <h2 className="text-sm font-semibold uppercase tracking-wider text-slate-400">
        Сведения о системе
      </h2>
      <dl className="mt-3 grid grid-cols-1 gap-2 sm:grid-cols-2">
        <div>
          <dt className="text-xs text-slate-500">Модель CPU</dt>
          <dd className="font-mono text-sm text-slate-200">{info.cpu_model}</dd>
        </div>
        <div>
          <dt className="text-xs text-slate-500">Логические потоки</dt>
          <dd className="font-mono text-sm text-slate-200">{info.logical_threads}</dd>
        </div>
        <div>
          <dt className="text-xs text-slate-500">Физические ядра</dt>
          <dd className="font-mono text-sm text-slate-200">{info.physical_cores}</dd>
        </div>
        <div>
          <dt className="text-xs text-slate-500">Макс. потоков</dt>
          <dd className="font-mono text-sm text-slate-200">{info.max_threads}</dd>
        </div>
      </dl>
    </section>
  );
}
