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

interface SpeedupChartProps {
  runs: SeidelRun[];
  bestThreads: number;
}

export function SpeedupChart({ runs, bestThreads }: SpeedupChartProps) {
  const data = runs.map((r) => ({
    threads: r.threads,
    speedup: Math.round(r.speedup * 100) / 100,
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
            tick={{ fill: '#94a3b8', fontSize: 12 }}
            stroke="#64748b"
          />
          <Tooltip
            contentStyle={{
              backgroundColor: '#1e293b',
              border: '1px solid #334155',
              borderRadius: '8px',
            }}
            labelStyle={{ color: '#94a3b8' }}
            formatter={(value: number) => [value, 'Ускорение']}
            labelFormatter={(label) =>
              Number(label) === bestThreads
                ? `Потоков: ${label} (рекомендуемое)`
                : `Потоков: ${label}`
            }
          />
          <Legend wrapperStyle={{ fontSize: 12 }} />
          <Line
            type="monotone"
            dataKey="speedup"
            name="Ускорение"
            stroke="#38bdf8"
            strokeWidth={2}
            dot={(props) => {
              const { cx, cy, payload } = props as { cx: number; cy: number; payload: { threads: number } };
              const isBest = payload.threads === bestThreads;
              const r = isBest ? 5 : 4;
              const fill = isBest ? '#22c55e' : '#38bdf8';
              return <circle cx={cx} cy={cy} r={r} fill={fill} />;
            }}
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
