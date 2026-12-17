import { useCallback, useEffect, useMemo, useState } from 'react'
import { BarChart3, Play } from 'lucide-react'
import type { PageProps } from '../App'
import { Empty, Panel } from '../components/Ui'
import { api } from '../services/api'
import type { Process, ScheduleResult } from '../types'

const algorithms = [{ id: 'fcfs', label: 'FCFS' }, { id: 'sjf', label: 'SJF' }, { id: 'rr', label: 'Round Robin' }, { id: 'priority', label: 'Priority' }]
export default function Scheduling({ notify }: PageProps) {
  const [algorithm, setAlgorithm] = useState('fcfs')
  const [quantum, setQuantum] = useState(2)
  const [result, setResult] = useState<ScheduleResult | null>(null)
  const [comparisons, setComparisons] = useState<ScheduleResult[]>([])
  const [processes, setProcesses] = useState<Process[]>([])
  const [busy, setBusy] = useState(false)
  const load = useCallback(() => api.processes().then(setProcesses).catch((e) => notify('error', e.message)), [notify])
  useEffect(() => { void load() }, [load])
  const run = async () => { setBusy(true); try { setResult(await api.schedule(algorithm, quantum)) } catch (e) { notify('error', (e as Error).message) } finally { setBusy(false) } }
  const compare = async () => { setBusy(true); try { setComparisons(await Promise.all(algorithms.map((a) => api.schedule(a.id, quantum)))); notify('success', 'All scheduling algorithms compared') } catch (e) { notify('error', (e as Error).message) } finally { setBusy(false) } }
  const duration = useMemo(() => Math.max(1, ...(result?.timeline.map((t) => t.end) ?? [1])), [result])
  return <div className="page-stack">
    <div className="section-intro"><div><span className="kicker">CPU LABORATORY</span><h2>Scheduling simulator</h2><p>Run the preserved C++ scheduling algorithms against Ready processes.</p></div><div className="mini-stat"><strong>{processes.filter((p) => p.state === 'Ready').length}</strong><span>schedulable</span></div></div>
    <Panel title="Simulation controls" subtitle="Choose an algorithm and inspect its timing behavior">
      <div className="scheduler-controls"><div className="segmented">{algorithms.map((item) => <button className={algorithm === item.id ? 'selected' : ''} key={item.id} onClick={() => setAlgorithm(item.id)}>{item.label}</button>)}</div>{algorithm === 'rr' && <label className="compact-field"><span>Quantum</span><input type="number" min="1" value={quantum} onChange={(e) => setQuantum(+e.target.value)} /></label>}<button className="button primary" disabled={busy} onClick={() => void run()}><Play size={16} /> Run simulation</button><button className="button secondary" disabled={busy} onClick={() => void compare()}><BarChart3 size={16} /> Compare all</button></div>
    </Panel>
    {!result ? <Panel title="Gantt chart"><Empty>Run a simulation to generate a live execution timeline.</Empty></Panel> : <>
      <Panel title={result.algorithm} subtitle={`Average wait ${result.averageWaitingTime.toFixed(2)} · turnaround ${result.averageTurnaroundTime.toFixed(2)}`}>
        <div className="gantt"><div className="gantt-track">{result.timeline.map((slice, index) => <div key={`${slice.pid}-${index}`} className={slice.pid === 0 ? 'gantt-idle' : `gantt-p${slice.pid % 6}`} style={{ width: `${(slice.end - slice.start) / duration * 100}%` }}><span>{slice.pid === 0 ? 'IDLE' : `P${slice.pid}`}</span><small>{slice.start}–{slice.end}</small></div>)}</div><div className="gantt-scale"><span>0</span><span>{duration}</span></div></div>
      </Panel>
      <Panel title="Process metrics"><div className="table-wrap"><table><thead><tr><th>PID</th><th>Arrival</th><th>Burst</th><th>Waiting</th><th>Turnaround</th><th>Completion</th></tr></thead><tbody>{result.metrics.map((m) => <tr key={m.pid}><td className="mono">P{m.pid}</td><td>{m.arrivalTime}</td><td>{m.burstTime}</td><td>{m.waitingTime}</td><td>{m.turnaroundTime}</td><td>{m.completionTime}</td></tr>)}</tbody></table></div></Panel>
    </>}
    {comparisons.length > 0 && <Panel title="Algorithm comparison" subtitle="Lower is better"><div className="comparison-grid">{comparisons.map((item) => <div className="comparison-card" key={item.algorithm}><span>{item.algorithm}</span><strong>{item.averageWaitingTime.toFixed(2)}</strong><small>avg. waiting time</small><div className="comparison-bar"><i style={{ width: `${Math.min(100, item.averageWaitingTime * 10 + 4)}%` }} /></div><b>{item.averageTurnaroundTime.toFixed(2)} turnaround</b></div>)}</div></Panel>}
  </div>
}
