import axios from 'axios';
import type { SystemInfo, SystemInfoError } from '@/models/SystemInfo';

export async function fetchSystemInfo(): Promise<SystemInfo> {
  const { data, status } = await axios.get<SystemInfo | SystemInfoError>(
    '/api/system-info',
    { validateStatus: () => true }
  );
  if (status >= 400 && 'error' in data) {
    throw new Error(`${(data as SystemInfoError).error}: ${(data as SystemInfoError).details}`);
  }
  return data as SystemInfo;
}
