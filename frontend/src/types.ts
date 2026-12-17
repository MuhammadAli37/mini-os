export type ProcessState = 'New' | 'Ready' | 'Running' | 'Waiting' | 'Terminated'

export interface Process {
  pid: number
  name: string
  arrivalTime: number
  burstTime: number
  remainingTime: number
  priority: number
  memoryBytes: number
  state: ProcessState
  suspended: boolean
}

export interface MemoryBlock { start: number; end: number; size: number; pid: number | null }
export interface MemoryState {
  total: number
  used: number
  available: number
  externalFragmentation: number
  blocks: MemoryBlock[]
}

export interface DeadlockState {
  processCount: number
  resourceCount: number
  available: number[]
  allocation: number[][]
  maximum: number[][]
  need: number[][]
  safe: boolean
  sequence: number[]
}

export interface SystemState {
  status: string
  totalProcesses: number
  readyProcesses: number
  runningProcesses: number
  waitingProcesses: number
  terminatedProcesses: number
  memory: MemoryState
  resources: DeadlockState
}

export interface ScheduleResult {
  algorithm: string
  timeline: { pid: number; start: number; end: number }[]
  metrics: { pid: number; arrivalTime: number; burstTime: number; waitingTime: number; turnaroundTime: number; completionTime: number }[]
  averageWaitingTime: number
  averageTurnaroundTime: number
}

export interface FileEntry { name: string; path: string; directory: boolean; size: number }
export interface FileNode { name: string; path: string; directory: boolean; size?: number; children?: FileNode[] }
export interface FilesState { currentPath: string; path: string; entries: FileEntry[]; tree: FileNode }
