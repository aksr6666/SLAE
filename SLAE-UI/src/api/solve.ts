import axios from 'axios';
import type { SolveRequest } from '@/models/SolveRequest';
import type { SolveResponse, SolveError } from '@/models/SolveResponse';

export async function postSolve(request: SolveRequest): Promise<SolveResponse> {
  const { data, status } = await axios.post<SolveResponse | SolveError>(
    '/api/solve',
    request,
    {
      headers: { 'Content-Type': 'application/json' },
      validateStatus: () => true,
    }
  );
  if (status >= 400 && 'error' in data) {
    throw new Error(`${(data as SolveError).error}: ${(data as SolveError).details}`);
  }
  return data as SolveResponse;
}
