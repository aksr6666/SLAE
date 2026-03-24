import { useCallback, useRef } from 'react';
import type { SystemInfo } from '@/models/SystemInfo';
import type { ProblemSpec } from '@/models/SolveRequest';

const MATRIX_TYPES = [{ value: 'diagonal_dominant', label: 'Диагональное преобладание' }] as const;

export type ProblemSourceType = 'autogenerate' | 'file';
export type ThreadsMode = 'manual' | 'auto';

export interface ProblemConfigState {
  problemSource: ProblemSourceType;
  matrixSize: number;
  matrixType: string;
  loadedFile: { A: number[][]; b: number[] } | null;
  method: string;
  epsilon: string;
  maxIterations: number;
  threadsMode: ThreadsMode;
  manualThreads: number;
}

const DEFAULT_EPSILON = '1e-6';
const DEFAULT_MAX_ITERATIONS = 10000;
const DEFAULT_SIZE = 1000;

const STORAGE_KEY = 'slae-ui-config';

function loadStoredConfig(systemInfo: SystemInfo | null): Partial<ProblemConfigState> {
  try {
    const raw = localStorage.getItem(STORAGE_KEY);
    if (!raw) return {};
    const parsed = JSON.parse(raw) as Partial<ProblemConfigState>;
    if (systemInfo && typeof parsed.manualThreads === 'number') {
      parsed.manualThreads = Math.min(
        Math.max(1, parsed.manualThreads),
        systemInfo.logical_threads
      );
    }
    return parsed;
  } catch {
    return {};
  }
}

export function getInitialConfig(systemInfo: SystemInfo | null): ProblemConfigState {
  const stored = loadStoredConfig(systemInfo);
  const logical = systemInfo?.logical_threads ?? 4;
  return {
    problemSource: (stored.problemSource as ProblemSourceType) ?? 'autogenerate',
    matrixSize: stored.matrixSize ?? DEFAULT_SIZE,
    matrixType: stored.matrixType ?? MATRIX_TYPES[0].value,
    loadedFile: stored.loadedFile ?? null,
    method: stored.method ?? 'seidel',
    epsilon: stored.epsilon ?? DEFAULT_EPSILON,
    maxIterations: stored.maxIterations ?? DEFAULT_MAX_ITERATIONS,
    threadsMode: (stored.threadsMode as ThreadsMode) ?? 'manual',
    manualThreads: Math.min(
      Math.max(1, stored.manualThreads ?? Math.min(4, logical)),
      systemInfo ? systemInfo.logical_threads : 1
    ),
  };
}

export function persistConfig(state: ProblemConfigState): void {
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify({
      problemSource: state.problemSource,
      matrixSize: state.matrixSize,
      matrixType: state.matrixType,
      loadedFile: state.loadedFile,
      method: state.method,
      epsilon: state.epsilon,
      maxIterations: state.maxIterations,
      threadsMode: state.threadsMode,
      manualThreads: state.manualThreads,
    }));
  } catch {
    /* ignore */
  }
}

interface ProblemConfigProps {
  systemInfo: SystemInfo | null;
  config: ProblemConfigState;
  onConfigChange: (patch: Partial<ProblemConfigState>) => void;
  disabled?: boolean;
}

export function ProblemConfig({
  systemInfo,
  config,
  onConfigChange,
  disabled = false,
}: ProblemConfigProps) {
  const fileInputRef = useRef<HTMLInputElement>(null);

  const handleFileChange = useCallback(
    (e: React.ChangeEvent<HTMLInputElement>) => {
      const file = e.target.files?.[0];
      if (!file) return;
      const reader = new FileReader();
      reader.onload = () => {
        try {
          const text = reader.result as string;
          const json = JSON.parse(text) as { A?: number[][]; b?: number[] };
          const A = json.A;
          const b = json.b;
          if (!Array.isArray(A) || !Array.isArray(b)) {
            onConfigChange({ loadedFile: null });
            return;
          }
          const rows = A.length;
          const cols = A[0]?.length ?? 0;
          if (rows !== b.length || rows !== cols) {
            onConfigChange({ loadedFile: null });
            return;
          }
          onConfigChange({
            problemSource: 'file',
            loadedFile: { A, b },
          });
        } catch {
          onConfigChange({ loadedFile: null });
        }
      };
      reader.readAsText(file);
      e.target.value = '';
    },
    [onConfigChange]
  );

  const logicalThreads = systemInfo?.logical_threads ?? 1;
  const threadOptions = Array.from({ length: logicalThreads }, (_, i) => i + 1);

  return (
    <section className="rounded-xl border border-slate-700 bg-slate-800/50 p-4">
      <h2 className="text-sm font-semibold uppercase tracking-wider text-slate-400">
        Настройка задачи
      </h2>

      {/* A. Problem source */}
      <div className="mt-4">
        <span className="text-xs font-medium text-slate-500">Источник задачи</span>
        <div className="mt-2 flex flex-wrap gap-4">
          <label className="flex cursor-pointer items-center gap-2">
            <input
              type="radio"
              name="problemSource"
              checked={config.problemSource === 'autogenerate'}
              onChange={() =>
                onConfigChange({ problemSource: 'autogenerate', loadedFile: null })
              }
              disabled={disabled}
              className="rounded border-slate-600 bg-slate-700 text-cyan-500 focus:ring-cyan-500"
            />
            <span className="text-sm">Автогенерация системы</span>
          </label>
          <label className="flex cursor-pointer items-center gap-2">
            <input
              type="radio"
              name="problemSource"
              checked={config.problemSource === 'file'}
              onChange={() => onConfigChange({ problemSource: 'file' })}
              disabled={disabled}
              className="rounded border-slate-600 bg-slate-700 text-cyan-500 focus:ring-cyan-500"
            />
            <span className="text-sm">Загрузить систему из файла</span>
          </label>
        </div>

        {config.problemSource === 'autogenerate' && (
          <div className="mt-3 flex flex-wrap gap-4">
            <div>
              <label className="block text-xs text-slate-500">
                <span className="inline-flex items-center gap-1">
                  Размер матрицы (N)
                  <span
                    className="inline-flex h-3.5 w-3.5 cursor-help items-center justify-center rounded-full border border-slate-500 text-[9px] text-slate-300"
                    title="Размер квадратной матрицы N×N. Чем больше N, тем больше система и тем дольше выполняется решение."
                  >
                    ?
                  </span>
                </span>
              </label>
              <input
                type="number"
                min={1}
                max={100000}
                value={config.matrixSize}
                onChange={(e) =>
                  onConfigChange({
                    matrixSize: Math.max(1, Math.min(100000, parseInt(e.target.value, 10) || 1)),
                  })
                }
                disabled={disabled}
                className="mt-1 w-28 rounded border border-slate-600 bg-slate-700 px-2 py-1.5 font-mono text-sm focus:border-cyan-500 focus:outline-none focus:ring-1 focus:ring-cyan-500"
              />
            </div>
            <div>
              <label className="block text-xs text-slate-500">Тип матрицы</label>
              <select
                value={config.matrixType}
                onChange={(e) => onConfigChange({ matrixType: e.target.value })}
                disabled={disabled}
                className="mt-1 rounded border border-slate-600 bg-slate-700 px-2 py-1.5 text-sm focus:border-cyan-500 focus:outline-none focus:ring-1 focus:ring-cyan-500"
              >
                {MATRIX_TYPES.map(({ value, label }) => (
                  <option key={value} value={value}>
                    {label}
                  </option>
                ))}
              </select>
            </div>
          </div>
        )}

        {config.problemSource === 'file' && (
          <div className="mt-3">
            <input
              ref={fileInputRef}
              type="file"
              accept=".json"
              onChange={handleFileChange}
              className="hidden"
            />
            <button
              type="button"
              onClick={() => fileInputRef.current?.click()}
              disabled={disabled}
              className="rounded border border-slate-600 bg-slate-700 px-3 py-1.5 text-sm hover:bg-slate-600 disabled:opacity-50"
            >
              Выбрать файл .json
            </button>
            {config.loadedFile && (
              <p className="mt-2 text-xs text-slate-400">
                Загружено: матрица {config.loadedFile.A.length}×{config.loadedFile.A[0]?.length ?? 0},{' '}
                длина вектора {config.loadedFile.b.length}
              </p>
            )}
          </div>
        )}
      </div>

      {/* B. Solver settings */}
      <div className="mt-5">
        <span className="text-xs font-medium text-slate-500">Параметры решателя</span>
        <div className="mt-2 flex flex-wrap gap-4">
          <div>
            <label className="block text-xs text-slate-500">Метод</label>
            <select
              value={config.method}
              disabled={disabled}
              className="mt-1 rounded border border-slate-600 bg-slate-700 px-2 py-1.5 text-sm focus:border-cyan-500 focus:outline-none"
            >
              <option value="seidel">Гаусса–Зейделя</option>
            </select>
          </div>
          <div>
            <label className="block text-xs text-slate-500">
              <span className="inline-flex items-center gap-1">
                Эпсилон
                <span
                  className="inline-flex h-3.5 w-3.5 cursor-help items-center justify-center rounded-full border border-slate-500 text-[9px] text-slate-300"
                  title="Допустимая погрешность (критерий остановки итераций). Меньше эпсилон — точнее решение, но больше итераций и время работы."
                >
                  ?
                </span>
              </span>
            </label>
            <input
              type="text"
              value={config.epsilon}
              onChange={(e) => onConfigChange({ epsilon: e.target.value })}
              disabled={disabled}
              placeholder="1e-6"
              className="mt-1 w-28 rounded border border-slate-600 bg-slate-700 px-2 py-1.5 font-mono text-sm focus:border-cyan-500 focus:outline-none focus:ring-1 focus:ring-cyan-500"
            />
          </div>
          <div>
            <label className="block text-xs text-slate-500">
              <span className="inline-flex items-center gap-1">
                Макс. итераций
                <span
                  className="inline-flex h-3.5 w-3.5 cursor-help items-center justify-center rounded-full border border-slate-500 text-[9px] text-slate-300"
                  title="Жёсткий предел числа итераций метода. Помогает избежать бесконечной работы, если метод плохо сходится."
                >
                  ?
                </span>
              </span>
            </label>
            <input
              type="number"
              min={1}
              value={config.maxIterations}
              onChange={(e) =>
                onConfigChange({
                  maxIterations: Math.max(1, parseInt(e.target.value, 10) || 1),
                })
              }
              disabled={disabled}
              className="mt-1 w-28 rounded border border-slate-600 bg-slate-700 px-2 py-1.5 font-mono text-sm focus:border-cyan-500 focus:outline-none focus:ring-1 focus:ring-cyan-500"
            />
          </div>
        </div>
      </div>

      {/* C. Threads mode */}
      <div className="mt-5">
        <span className="text-xs font-medium text-slate-500">Режим потоков</span>
        <div className="mt-2 flex flex-wrap gap-4">
          <label className="flex cursor-pointer items-center gap-2">
            <input
              type="radio"
              name="threadsMode"
              checked={config.threadsMode === 'manual'}
              onChange={() => onConfigChange({ threadsMode: 'manual' })}
              disabled={disabled}
              className="rounded border-slate-600 bg-slate-700 text-cyan-500 focus:ring-cyan-500"
            />
            <span className="text-sm">Вручную</span>
          </label>
          <label className="flex cursor-pointer items-center gap-2">
            <input
              type="radio"
              name="threadsMode"
              checked={config.threadsMode === 'auto'}
              onChange={() => onConfigChange({ threadsMode: 'auto' })}
              disabled={disabled}
              className="rounded border-slate-600 bg-slate-700 text-cyan-500 focus:ring-cyan-500"
            />
            <span className="text-sm">Автоподбор</span>
          </label>
        </div>
        {config.threadsMode === 'manual' && (
          <div className="mt-3">
            <label className="block text-xs text-slate-500">Количество потоков</label>
            <select
              value={config.manualThreads}
              onChange={(e) =>
                onConfigChange({ manualThreads: Math.max(1, parseInt(e.target.value, 10)) })
              }
              disabled={disabled}
              className="mt-1 rounded border border-slate-600 bg-slate-700 px-2 py-1.5 text-sm focus:border-cyan-500 focus:outline-none"
            >
              {threadOptions.map((n) => (
                <option key={n} value={n}>
                  {n}
                </option>
              ))}
            </select>
          </div>
        )}
        {config.threadsMode === 'auto' && (
          <p className="mt-2 text-xs text-slate-400">
            Будет выполнено тестирование для числа потоков от 1 до {logicalThreads}; будет выбрано лучшее значение.
          </p>
        )}
      </div>
    </section>
  );
}

export function buildProblemSpec(config: ProblemConfigState): ProblemSpec | null {
  if (config.problemSource === 'autogenerate') {
    return {
      type: 'autogenerate',
      size: config.matrixSize,
      matrix_type: 'diagonal_dominant',
    };
  }
  if (config.problemSource === 'file' && config.loadedFile) {
    return {
      type: 'explicit',
      A: config.loadedFile.A,
      b: config.loadedFile.b,
    };
  }
  return null;
}
