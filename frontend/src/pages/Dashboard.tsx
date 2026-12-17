import { useCallback, useEffect, useState } from 'react'
import { Activity, Blocks, Cpu, HardDrive, RefreshCw, ShieldCheck } from 'lucide-react'
import type { PageProps } from '../App'
import { Empty, Loading, Panel, StatCard, StateBadge } from '../components/Ui'
import { api } from '../services/api'
import type { Process, SystemState } from '../types'

export default function Dashboard({ notify }: PageProps) {
  const [system, setSystem] = useState<SystemState | null>(null)
  const [processes, setProcesses] = useState<Process[]>([])
  const [loading, setLoading] = useState(true)
  const load = useCallback(async () => {
    try {
      const [nextSystem, nextProcesses] = await Promise.all([api.system(), api.processes()])
      setSystem(nextSystem); setProcesses(nextProcesses)
    } catch (error) { notify('error', (error as Error).message) }
    finally { setLoading(false) }
  }, [notify])
  useEffect(() => { void load() }, [load])
  if (loading) return <Loading />
  if (!system) return <Empty>Start the C++ backend to view live system telemetry.</Empty>
  const memoryPercent = Math.round(system.memory.used / system.memory.total * 100)
  return <div className="page-stack">
    <div className="hero-row">
      <div><span className="kicker">LIVE SYSTEM TELEMETRY</span><h2>Good evening, operator.</h2><p>Your simulated system is stable and accepting operations.</p></div>
      <button className="button secondary" onClick={() => void load()}><RefreshCw size={16} /> Refresh</button>
    </div>
    <div className="stats-grid">
      <StatCard label="Total processes" value={system.totalProcesses} detail={`${system.readyProcesses} queued and ready`} icon={<Activity />} />
      <StatCard label="Memory used" value={`${system.memory.used} B`} detail={`${system.memory.available} B available`} icon={<Blocks />} tone="violet" />
      <StatCard label="CPU state" value={system.runningProcesses ? 'Active' : 'Idle'} detail={`${system.runningProcesses} process running`} icon={<Cpu />} tone="amber" />
      <StatCard label="Banker state" value={system.resources.safe ? 'Safe' : 'Unsafe'} detail={`${system.resources.resourceCount} resource classes`} icon={<ShieldCheck />} tone={system.resources.safe ? 'green' : 'red'} />
    </div>
    <div className="dashboard-grid">
      <Panel title="Memory map" subtitle="Contiguous physical allocation" action={<span className="metric-label">{memoryPercent}% utilized</span>}>
        <div className="memory-strip large">
          {system.memory.blocks.map((block) => <div key={block.start} className={block.pid === null ? 'memory-free' : 'memory-used'} style={{ width: `${block.size / system.memory.total * 100}%` }} title={`${block.pid === null ? 'Free' : `P${block.pid}`} · ${block.size} bytes`} />)}
        </div>
        <div className="memory-summary"><span><i className="legend used" />Allocated <strong>{system.memory.used} B</strong></span><span><i className="legend free" />Available <strong>{system.memory.available} B</strong></span><span><HardDrive size={14} />Fragmentation <strong>{system.memory.externalFragmentation} B</strong></span></div>
      </Panel>
      <Panel title="Resource safety" subtitle="Banker's Algorithm snapshot">
        <div className={`safety-orb ${system.resources.safe ? 'safe' : 'unsafe'}`}><ShieldCheck /><div><strong>{system.resources.safe ? 'System is safe' : 'Unsafe allocation'}</strong><span>{system.resources.safe ? `Sequence ${system.resources.sequence.map((p) => `P${p}`).join(' → ')}` : 'Potential deadlock detected'}</span></div></div>
        <div className="resource-chips">{system.resources.available.map((value, i) => <span key={i}>R{i}<strong>{value}</strong></span>)}</div>
      </Panel>
    </div>
    <Panel title="Process activity" subtitle="Current process control blocks" action={<span className="live-label"><i /> LIVE</span>}>
      {processes.length === 0 ? <Empty>No processes yet. Create one from Process Management.</Empty> : <div className="table-wrap"><table><thead><tr><th>PID</th><th>Name</th><th>State</th><th>Burst</th><th>Remaining</th><th>Priority</th><th>Memory</th></tr></thead><tbody>{processes.slice(-6).map((process) => <tr key={process.pid}><td className="mono">P{process.pid}</td><td>{process.name}</td><td><StateBadge state={process.state} /></td><td>{process.burstTime}</td><td>{process.remainingTime}</td><td>{process.priority}</td><td>{process.memoryBytes} B</td></tr>)}</tbody></table></div>}
    </Panel>
  </div>
}
