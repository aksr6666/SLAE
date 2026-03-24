/**
 * Request body for POST /api/solve
 * Exact format per backend README.
 */
export type ProblemSource = 'autogenerate' | 'explicit';

export interface ProblemAutogenerate {
  type: 'autogenerate';
  size: number;
  matrix_type: 'diagonal_dominant';
}

export interface ProblemExplicit {
  type: 'explicit';
  A: number[][];
  b: number[];
}

export type ProblemSpec = ProblemAutogenerate | ProblemExplicit;

export interface SolveRequest {
  method: 'seidel';
  threads?: number; // optional: present = manual, absent = auto-tune
  epsilon: number;
  max_iterations: number;
  problem: ProblemSpec;
}
