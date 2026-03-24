/**
 * Response from POST /api/solve
 * Exact format per backend README.
 */
export interface SeidelRun {
  threads: number;
  iterations: number;
  time_ms: number;
  converged: number; // 1 | 0
  speedup: number;
  efficiency: number;
  residual_norm: number;
}

export interface SeidelResult {
  runs: SeidelRun[];
  best_threads: number;
}

export interface GaussResult {
  time_ms: number;
  residual_norm: number;
}

export interface ComparisonResult {
  max_difference: number;
  solution_valid: number; // 1 | 0
}

export interface SolveResponse {
  seidel: SeidelResult;
  gauss: GaussResult;
  comparison: ComparisonResult;
}

export interface SolveError {
  error: string;
  details: string;
}
