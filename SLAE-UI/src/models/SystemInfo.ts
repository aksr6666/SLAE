/**
 * Response from GET /api/system-info
 */
export interface SystemInfo {
  cpu_model: string;
  logical_threads: number;
  physical_cores: number;
  max_threads: number;
  recommended_threads: number[];
}

export interface SystemInfoError {
  error: string;
  details: string;
}
