import type { DeadlockState, FilesState, MemoryState, Process, ScheduleResult, SystemState } from '../types'

const jsonHeaders = { 'Content-Type': 'application/json' }

async function request<T>(path: string, init?: RequestInit): Promise<T> {
  const response = await fetch(path, init)
  const body = await response.json().catch(() => ({ error: `HTTP ${response.status}` }))
  if (!response.ok) throw new Error(body.error ?? `Request failed with HTTP ${response.status}`)
  return body as T
}

const mutate = <T>(path: string, method: string, body?: unknown) =>
  request<T>(path, { method, headers: jsonHeaders, body: body === undefined ? undefined : JSON.stringify(body) })

export const api = {
  health: () => request<{ status: string }>('/api/health'),
  system: () => request<SystemState>('/api/system'),
  processes: async () => (await request<{ processes: Process[] }>('/api/processes')).processes,
  createProcess: (body: { name: string; burstTime: number; priority: number; arrivalTime: number }) => mutate<Process>('/api/processes', 'POST', body),
  processAction: (pid: number, action: 'suspend' | 'resume' | 'run') => mutate<Process>(`/api/processes/${pid}/${action}`, 'POST', action === 'run' ? { timeUnits: 1 } : undefined),
  terminateProcess: (pid: number) => mutate<Process>(`/api/processes/${pid}`, 'DELETE'),
  schedule: (algorithm: string, quantum = 2) => mutate<ScheduleResult>('/api/scheduling/run', 'POST', { algorithm, quantum }),
  memory: () => request<MemoryState>('/api/memory'),
  allocate: (pid: number, bytes: number, strategy: string) => mutate<MemoryState>('/api/memory/allocate', 'POST', { pid, bytes, strategy }),
  deallocate: (pid: number) => mutate<MemoryState>('/api/memory/deallocate', 'POST', { pid }),
  files: (path?: string) => request<FilesState>(`/api/files${path ? `?path=${encodeURIComponent(path)}` : ''}`),
  createEntry: (path: string, type: 'file' | 'directory') => mutate('/api/files', 'POST', { path, type }),
  fileAction: (body: Record<string, unknown>) => mutate<{ message: string; content: string; currentPath: string }>('/api/files', 'PUT', body),
  deleteEntry: (path: string) => mutate(`/api/files?path=${encodeURIComponent(path)}`, 'DELETE'),
  deadlock: () => request<DeadlockState>('/api/deadlock'),
  configureDeadlock: (processes: number, resources: number) => mutate<DeadlockState>('/api/deadlock/configure', 'POST', { processes, resources }),
  updateDeadlock: (state: Pick<DeadlockState, 'available' | 'maximum' | 'allocation'>) => mutate<DeadlockState>('/api/deadlock', 'PUT', state),
  checkDeadlock: () => mutate<DeadlockState>('/api/deadlock/check', 'POST'),
  deadlockDemo: (state: 'safe' | 'unsafe') => mutate<DeadlockState>('/api/deadlock/demo', 'POST', { state }),
  terminal: (command: string) => mutate<{ output: string; continue: boolean }>('/api/terminal/execute', 'POST', { command }),
}
