import { useEffect, useCallback, useReducer } from 'react';
import { fetchSystemInfo } from '@/api/systemInfo';
import { postSolve } from '@/api/solve';
import type { SystemInfo } from '@/models/SystemInfo';
import type { SolveRequest } from '@/models/SolveRequest';
import type { SolveResponse } from '@/models/SolveResponse';
import { SystemInfoPanel } from '@/components/SystemInfoPanel';
import {
  ProblemConfig,
  getInitialConfig,
  persistConfig,
  buildProblemSpec,
  type ProblemConfigState,
} from '@/components/ProblemConfig';
import { SolverControls } from '@/components/SolverControls';
import { ResultsSummary } from '@/components/ResultsSummary';
import { ComparisonSection } from '@/components/ComparisonSection';
import { TimeChart } from '@/components/charts/TimeChart';
import { SpeedupChart } from '@/components/charts/SpeedupChart';
import { EfficiencyChart } from '@/components/charts/EfficiencyChart';
import { IterationsChart } from '@/components/charts/IterationsChart';
import { ResidualChart } from '@/components/charts/ResidualChart';

const initialSystemInfo = null as SystemInfo | null;

function configReducer(state: ProblemConfigState, patch: Partial<ProblemConfigState>): ProblemConfigState {
  const next = { ...state, ...patch };
  return next;
}

function parseEpsilon(s: string): number {
  const t = s.trim().toLowerCase();
  if (t.includes('e')) {
    const [base, exp] = t.split('e');
    return parseFloat(base || '1') * Math.pow(10, parseInt(exp || '0', 10));
  }
  return parseFloat(s) || 1e-6;
}

function validateAndBuildRequest(
  config: ProblemConfigState,
  systemInfo: SystemInfo | null
): { request: SolveRequest; error: string | null } {
  const problem = buildProblemSpec(config);
  if (!problem) {
    return { request: null as unknown as SolveRequest, error: 'Некорректная задача: выберите автогенерацию или загрузите файл.' };
  }
  const epsilon = parseEpsilon(config.epsilon);
  if (!Number.isFinite(epsilon) || epsilon <= 0) {
    return { request: null as unknown as SolveRequest, error: 'Эпсилон должен быть положительным числом (например 1e-6).' };
  }
  if (!Number.isInteger(config.maxIterations) || config.maxIterations < 1) {
    return { request: null as unknown as SolveRequest, error: 'Макс. итераций должно быть целым положительным числом.' };
  }
  const maxThreads = systemInfo?.max_threads ?? 1;
  if (config.threadsMode === 'manual') {
    if (config.manualThreads < 1 || config.manualThreads > maxThreads) {
      return { request: null as unknown as SolveRequest, error: `Число потоков должно быть от 1 до ${maxThreads}.` };
    }
  }
  const request: SolveRequest = {
    method: 'seidel',
    epsilon,
    max_iterations: config.maxIterations,
    problem,
  };
  if (config.threadsMode === 'manual') {
    request.threads = config.manualThreads;
  }
  return { request, error: null };
}

export function Dashboard() {
  const [sysState, setSysState] = useReducer(
    (
      s: { info: SystemInfo | null; loading: boolean; error: string | null },
      a: { type: 'start' } | { type: 'ok'; info: SystemInfo } | { type: 'err'; error: string }
    ) => {
      if (a.type === 'start') return { ...s, loading: true, error: null };
      if (a.type === 'ok') return { info: a.info, loading: false, error: null };
      return { ...s, loading: false, error: a.error };
    },
    { info: initialSystemInfo, loading: true, error: null }
  );

  const [config, setConfig] = useReducer(configReducer, null as unknown as ProblemConfigState, () =>
    getInitialConfig(initialSystemInfo)
  );

  const [result, setResult] = useReducer(
    (_: SolveResponse | null, v: SolveResponse | null) => v,
    null
  );
  const [running, setRunning] = useReducer((_: boolean, v: boolean) => v, false);
  const [solveError, setSolveError] = useReducer((_: string | null, v: string | null) => v, null);
  const [showGaussTimeLine, setShowGaussTimeLine] = useReducer(
    (_: boolean, v: boolean) => v,
    false
  );

  useEffect(() => {
    setSysState({ type: 'start' });
    fetchSystemInfo()
      .then((info) => {
        setSysState({ type: 'ok', info });
        setConfig(getInitialConfig(info));
      })
      .catch((err: Error) => setSysState({ type: 'err', error: err.message }));
  }, []);

  useEffect(() => {
    persistConfig(config);
  }, [config]);

  const handleConfigChange = useCallback((patch: Partial<ProblemConfigState>) => {
    setConfig(patch);
  }, []);

  const handleSolve = useCallback(async () => {
    const { request, error: validationError } = validateAndBuildRequest(config, sysState.info);
    if (validationError) {
      setSolveError(validationError);
      return;
    }
    setSolveError(null);
    setRunning(true);
    try {
      const response = await postSolve(request);
      setResult(response);
      persistConfig(config);
    } catch (err: unknown) {
      setSolveError(err instanceof Error ? err.message : String(err));
    } finally {
      setRunning(false);
    }
  }, [config, sysState.info]);

  const canSolve = !!sysState.info && !!buildProblemSpec(config);
  const isAutoTune = config.threadsMode === 'auto';

  const exportJson = useCallback(() => {
    if (!result) return;
    const blob = new Blob([JSON.stringify(result, null, 2)], { type: 'application/json' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = `slae-results-${Date.now()}.json`;
    a.click();
    URL.revokeObjectURL(url);
  }, [result]);

  return (
    <div className="min-h-screen bg-slate-900 text-slate-100">
      <header className="border-b border-slate-700 bg-slate-800/80 px-4 py-4">
        <h1 className="text-xl font-bold tracking-tight text-slate-100">
          Исследовательский интерфейс СЛАУ
        </h1>
        <p className="mt-1 text-sm text-slate-400">
          Решатель Гаусса–Зейделя и масштабирование по потокам
        </p>
      </header>

      {/* Global loading */}
      {sysState.loading && (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-slate-900/80">
          <div className="flex flex-col items-center gap-3">
            <span className="h-10 w-10 animate-spin rounded-full border-2 border-slate-500 border-t-cyan-400" />
            <span className="text-sm text-slate-400">Загрузка сведений о системе…</span>
          </div>
        </div>
      )}

      <main className="mx-auto max-w-6xl space-y-6 p-4">
        {/* API error alert */}
        {(sysState.error || solveError) && (
          <div
            role="alert"
            className="rounded-xl border border-red-900/50 bg-red-950/40 p-4 text-red-200"
          >
            <p className="font-medium">Ошибка</p>
            <p className="mt-1 text-sm">{sysState.error || solveError}</p>
          </div>
        )}

        <div className="grid gap-6 lg:grid-cols-3">
          <div className="lg:col-span-2 space-y-6">
            <SystemInfoPanel
              info={sysState.info}
              loading={sysState.loading}
              error={sysState.error}
            />
            <ProblemConfig
              systemInfo={sysState.info}
              config={config}
              onConfigChange={handleConfigChange}
              disabled={sysState.loading || running}
            />
            <SolverControls
              onSolve={handleSolve}
              running={running}
              disabled={!canSolve}
            />
          </div>
          <div />
        </div>

        {result && (
          <>
            <ResultsSummary data={result} isAutoTune={isAutoTune} />

            {result.gauss && (
              <ComparisonSection data={result} />
            )}

            <div className="flex flex-wrap items-center gap-3 border-b border-slate-700 pb-2">
              <div className="flex items-center gap-3">
                <h2 className="text-sm font-semibold uppercase tracking-wider text-slate-400">
                  Графики
                </h2>
                <label className="flex items-center gap-1 text-xs text-slate-400">
                  <input
                    type="checkbox"
                    className="h-3.5 w-3.5 rounded border-slate-600 bg-slate-800 text-cyan-500 focus:ring-cyan-500"
                    checked={showGaussTimeLine}
                    onChange={(e) => setShowGaussTimeLine(e.target.checked)}
                  />
                  <span>Показывать время Гаусса</span>
                </label>
              </div>
              <button
                type="button"
                onClick={exportJson}
                className="rounded border border-slate-600 bg-slate-700 px-2 py-1 text-xs hover:bg-slate-600"
              >
                Экспорт результатов (JSON)
              </button>
            </div>

            <div className="grid gap-6 sm:grid-cols-1 lg:grid-cols-2">
              <ChartCard title="Время от числа потоков" exportId="time-chart">
                <TimeChart
                  runs={result.seidel.runs}
                  bestThreads={result.seidel.best_threads}
                  gaussTimeMs={result.gauss.time_ms}
                  showGaussLine={showGaussTimeLine}
                />
              </ChartCard>
              <ChartCard title="Ускорение от числа потоков" exportId="speedup-chart">
                <SpeedupChart runs={result.seidel.runs} bestThreads={result.seidel.best_threads} />
              </ChartCard>
              <ChartCard title="Эффективность от числа потоков" exportId="efficiency-chart">
                <EfficiencyChart runs={result.seidel.runs} bestThreads={result.seidel.best_threads} />
              </ChartCard>
              <ChartCard title="Итерации от числа потоков" exportId="iterations-chart">
                <IterationsChart runs={result.seidel.runs} bestThreads={result.seidel.best_threads} />
              </ChartCard>
              <ChartCard
                title="Норма невязки от числа потоков (лог.)"
                exportId="residual-chart"
                className="lg:col-span-2"
              >
                <ResidualChart runs={result.seidel.runs} bestThreads={result.seidel.best_threads} />
              </ChartCard>
            </div>
          </>
        )}
      </main>
    </div>
  );
}

function ChartCard({
  title,
  exportId,
  children,
  className = '',
}: {
  title: string;
  exportId: string;
  children: React.ReactNode;
  className?: string;
}) {
  const handleExportPng = useCallback(() => {
    const el = document.getElementById(exportId);
    if (!el) return;
    import('html2canvas')
      .then(({ default: html2canvas }) =>
        html2canvas(el, { backgroundColor: '#1e293b', scale: 2 })
      )
      .then((canvas) => {
        const url = canvas.toDataURL('image/png');
        const a = document.createElement('a');
        a.href = url;
        a.download = `slae-${exportId}-${Date.now()}.png`;
        a.click();
      })
      .catch(() => {
        const svg = el.querySelector('svg');
        if (svg) {
          const svgData = new XMLSerializer().serializeToString(svg);
          const blob = new Blob([svgData], { type: 'image/svg+xml' });
          const url = URL.createObjectURL(blob);
          const a = document.createElement('a');
          a.href = url;
          a.download = `slae-${exportId}-${Date.now()}.svg`;
          a.click();
          URL.revokeObjectURL(url);
        }
      });
  }, [exportId]);

  return (
    <div className={`rounded-xl border border-slate-700 bg-slate-800/50 p-4 ${className}`}>
      <div className="mb-2 flex items-center justify-between">
        <h3 className="text-sm font-semibold text-slate-300">{title}</h3>
        <button
          type="button"
          onClick={handleExportPng}
          className="rounded border border-slate-600 bg-slate-700 px-2 py-1 text-xs hover:bg-slate-600"
        >
          Экспорт PNG
        </button>
      </div>
      <div id={exportId}>{children}</div>
    </div>
  );
}
