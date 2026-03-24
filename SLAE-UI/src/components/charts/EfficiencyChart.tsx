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

interface EfficiencyChartProps {
  runs: SeidelRun[];
  bestThreads: number;
}

export function EfficiencyChart({ runs, bestThreads }: EfficiencyChartProps) {
  const data = runs.map((r) => ({
    threads: r.threads,
    efficiency: Math.round(r.efficiency * 100) / 100,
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
            domain={[0, 1.1]}
            tickFormatter={(v) => `${(v * 100).toFixed(0)}%`}
          />
          <Tooltip
            contentStyle={{
              backgroundColor: '#1e293b',
              border: '1px solid #334155',
              borderRadius: '8px',
            }}
            labelStyle={{ color: '#94a3b8' }}
            formatter={(value: number) => [`${(value * 100).toFixed(2)}%`, 'Эффективность']}
            labelFormatter={(label) => `Потоков: ${label}`}
          />
          <Legend wrapperStyle={{ fontSize: 12 }} />
          <Line
            type="monotone"
            dataKey="efficiency"
            name="Эффективность"
            stroke="#a78bfa"
            strokeWidth={2}
            dot={{ fill: '#a78bfa', r: 4 }}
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
