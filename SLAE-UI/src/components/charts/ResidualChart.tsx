import {
  ResponsiveContainer,
  LineChart,
  Line,
  XAxis,
  YAxis,
  CartesianGrid,
  Tooltip,
  Legend,
  ReferenceLine,
} from 'recharts';
import type { SeidelRun } from '@/models/SolveResponse';

interface ResidualChartProps {
  runs: SeidelRun[];
  bestThreads: number;
}

export function ResidualChart({ runs, bestThreads }: ResidualChartProps) {
  const data = runs.map((r) => ({
    threads: r.threads,
    residual_norm: Math.max(r.residual_norm, 1e-20),
  })).sort((a, b) => a.threads - b.threads);

  return (
    <div className="h-72 w-full">
      <ResponsiveContainer width="100%" height="100%">
        <LineChart data={data} margin={{ top: 8, right: 16, left: 8, bottom: 8 }}>
          <CartesianGrid strokeDasharray="3 3" stroke="#334155" />
          <XAxis
            dataKey="threads"
            type="number"
            domain={['dataMin', 'dataMax']}
            tick={{ fill: '#94a3b8', fontSize: 12 }}
            stroke="#64748b"
          />
          <YAxis
            scale="log"
            domain={['auto', 'auto']}
            tick={{ fill: '#94a3b8', fontSize: 12 }}
            stroke="#64748b"
            tickFormatter={(v) => (v < 0.001 || v >= 1000 ? v.toExponential(1) : String(v))}
          />
          <Tooltip
            contentStyle={{
              backgroundColor: '#1e293b',
              border: '1px solid #334155',
              borderRadius: '8px',
            }}
            labelStyle={{ color: '#94a3b8' }}
            formatter={(value: number) => [
              typeof value === 'number' && (value < 1e-6 || value > 1e3)
                ? value.toExponential(4)
                : value,
              'Норма невязки',
            ]}
            labelFormatter={(label) => `Потоков: ${label}`}
          />
          <Legend wrapperStyle={{ fontSize: 12 }} />
          <Line
            type="monotone"
            dataKey="residual_norm"
            name="‖Ax − b‖ (лог. шкала)"
            stroke="#ec4899"
            strokeWidth={2}
            dot={{ fill: '#ec4899', r: 4 }}
            connectNulls
          />
          <ReferenceLine
            x={bestThreads}
            stroke="#22c55e"
            strokeDasharray="4 2"
          />
        </LineChart>
      </ResponsiveContainer>
    </div>
  );
}
