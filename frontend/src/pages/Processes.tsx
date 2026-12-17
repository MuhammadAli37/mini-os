import { useCallback, useEffect, useMemo, useState } from 'react'
import { CirclePause, CirclePlay, Play, Plus, RefreshCw, Skull } from 'lucide-react'
import type { PageProps } from '../App'
import { Empty, Loading, Panel, StateBadge } from '../components/Ui'
import { api } from '../services/api'
import type { Process } from '../types'

const emptyForm = { name: '', burstTime: 5, priority: 1, arrivalTime: 0 }
export default function Processes({ notify }: PageProps) {
  const [processes, setProcesses] = useState<Process[]>([])
  const [form, setForm] = useState(emptyForm)
  const [loading, setLoading] = useState(true)
  const [busy, setBusy] = useState(false)
  const load = useCallback(async () => { try { setProcesses(await api.processes()) } catch (e) { notify('error', (e as Error).message) } finally { setLoading(false) } }, [notify])
  useEffect(() => { void load() }, [load])
  const active = useMemo(() => processes.filter((p) => p.state !== 'Terminated').length, [processes])
  const create = async (event: React.FormEvent) => {
    event.preventDefault(); setBusy(true)
    try { await api.createProcess(form); setForm(emptyForm); await load(); notify('success', 'Process created in the C++ core') }
    catch (e) { notify('error', (e as Error).message) } finally { setBusy(false) }
  }
  const action = async (process: Process, kind: 'suspend' | 'resume' | 'run' | 'terminate') => {
    try { kind === 'terminate' ? await api.terminateProcess(process.pid) : await api.processAction(process.pid, kind); await load(); notify('success', `P${process.pid} ${kind} operation completed`) }
    catch (e) { notify('error', (e as Error).message) }
  }
  if (loading) return <Loading />
  return <div className="page-stack">
    <div className="section-intro"><div><span className="kicker">PROCESS CONTROL</span><h2>Lifecycle manager</h2><p>Create and control real PCB records in the C++ simulation.</p></div><div className="mini-stat"><strong>{active}</strong><span>active</span></div></div>
    <Panel title="Create process" subtitle="A new process enters the Ready state">
      <form className="form-grid process-form" onSubmit={create}>
        <label><span>Process name</span><input value={form.name} maxLength={64} required placeholder="e.g. compiler" onChange={(e) => setForm({ ...form, name: e.target.value })} /></label>
        <label><span>Burst time</span><input type="number" min="1" value={form.burstTime} onChange={(e) => setForm({ ...form, burstTime: +e.target.value })} /></label>
        <label><span>Priority</span><input type="number" min="0" value={form.priority} onChange={(e) => setForm({ ...form, priority: +e.target.value })} /></label>
        <label><span>Arrival</span><input type="number" min="0" value={form.arrivalTime} onChange={(e) => setForm({ ...form, arrivalTime: +e.target.value })} /></label>
        <button className="button primary" disabled={busy}><Plus size={16} />{busy ? 'Creating…' : 'Create process'}</button>
      </form>
    </Panel>
    <Panel title="Process control blocks" subtitle={`${processes.length} PCB records`} action={<button className="icon-button" onClick={() => void load()} aria-label="Refresh"><RefreshCw size={16} /></button>}>
      {processes.length === 0 ? <Empty>No processes have been created.</Empty> : <div className="table-wrap"><table><thead><tr><th>PID</th><th>Name</th><th>Lifecycle</th><th>Arrival</th><th>Burst</th><th>Remaining</th><th>Priority</th><th>Memory</th><th>Controls</th></tr></thead><tbody>{processes.map((p) => <tr key={p.pid}><td className="mono">P{p.pid}</td><td><strong>{p.name}</strong></td><td><StateBadge state={p.state} /></td><td>{p.arrivalTime}</td><td>{p.burstTime}</td><td>{p.remainingTime}</td><td>{p.priority}</td><td>{p.memoryBytes} B</td><td><div className="row-actions">{p.state !== 'Terminated' && <button title="Execute one unit" onClick={() => void action(p, 'run')}><Play size={15} /></button>}{p.suspended ? <button title="Resume" onClick={() => void action(p, 'resume')}><CirclePlay size={15} /></button> : p.state !== 'Terminated' && <button title="Suspend" onClick={() => void action(p, 'suspend')}><CirclePause size={15} /></button>}{p.state !== 'Terminated' && <button className="danger" title="Terminate" onClick={() => void action(p, 'terminate')}><Skull size={15} /></button>}</div></td></tr>)}</tbody></table></div>}
    </Panel>
  </div>
}
