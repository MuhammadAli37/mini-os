import { useCallback, useEffect, useState } from 'react'
import { AlertTriangle, CheckCircle2, FlaskConical, Play } from 'lucide-react'
import type { PageProps } from '../App'
import { Loading, Panel } from '../components/Ui'
import { api } from '../services/api'
import type { DeadlockState } from '../types'

export default function Deadlock({ notify }: PageProps) {
  const [model, setModel] = useState<DeadlockState | null>(null)
  const [processes, setProcesses] = useState(5)
  const [resources, setResources] = useState(3)
  const load = useCallback(() => api.deadlock().then(setModel).catch((e) => notify('error', e.message)), [notify])
  useEffect(() => { void load() }, [load])
  const configure = async () => { try { setModel(await api.configureDeadlock(processes, resources)); notify('success', 'Resource model reconfigured') } catch (e) { notify('error', (e as Error).message) } }
  const setCell = (kind: 'allocation' | 'maximum', row: number, column: number, value: number) => setModel((current) => { if (!current) return current; const matrix = current[kind].map((line) => [...line]); matrix[row][column] = Math.max(0, value); return { ...current, [kind]: matrix } })
  const saveAndCheck = async () => { if (!model) return; try { await api.updateDeadlock(model); setModel(await api.checkDeadlock()); notify('success', 'Banker safety check complete') } catch (e) { notify('error', (e as Error).message) } }
  const demo = async (state: 'safe' | 'unsafe') => { try { const next = await api.deadlockDemo(state); setModel(next); setProcesses(next.processCount); setResources(next.resourceCount); notify('success', `${state} scenario loaded`) } catch (e) { notify('error', (e as Error).message) } }
  if (!model) return <Loading />
  return <div className="page-stack">
    <div className="section-intro"><div><span className="kicker">RESOURCE SAFETY</span><h2>Banker's Algorithm</h2><p>Edit the live matrices and ask the C++ core to find a safe execution sequence.</p></div><div className={`safety-chip ${model.safe ? 'safe' : 'unsafe'}`}>{model.safe ? <CheckCircle2 /> : <AlertTriangle />}<div><strong>{model.safe ? 'SAFE STATE' : 'UNSAFE STATE'}</strong><span>{model.safe ? 'All processes can finish' : 'Potential deadlock'}</span></div></div></div>
    <Panel title="Model controls" subtitle="Configure dimensions or load a known scenario"><div className="deadlock-controls"><label><span>Processes</span><input type="number" min="1" max="32" value={processes} onChange={(e) => setProcesses(+e.target.value)} /></label><label><span>Resources</span><input type="number" min="1" max="16" value={resources} onChange={(e) => setResources(+e.target.value)} /></label><button className="button secondary" onClick={() => void configure()}>Configure</button><button className="button ghost" onClick={() => void demo('safe')}><FlaskConical size={15} /> Safe demo</button><button className="button ghost" onClick={() => void demo('unsafe')}><FlaskConical size={15} /> Unsafe demo</button></div></Panel>
    <Panel title="Available resources" subtitle="Instances not currently allocated"><div className="resource-inputs">{model.available.map((value, i) => <label key={i}><span>R{i}</span><input type="number" min="0" value={value} onChange={(e) => setModel({ ...model, available: model.available.map((v, x) => x === i ? Math.max(0, +e.target.value) : v) })} /></label>)}</div></Panel>
    <div className="matrix-grid"><Matrix title="Allocation matrix" matrix={model.allocation} onChange={(r, c, v) => setCell('allocation', r, c, v)} /><Matrix title="Maximum demand" matrix={model.maximum} onChange={(r, c, v) => setCell('maximum', r, c, v)} /><Matrix title="Need matrix" matrix={model.need} readOnly /></div>
    <Panel title="Safety analysis" subtitle="Need = Maximum − Allocation" action={<button className="button primary" onClick={() => void saveAndCheck()}><Play size={16} /> Run Banker's Algorithm</button>}>
      <div className={`safety-result ${model.safe ? 'safe' : 'unsafe'}`}><div className="safety-icon">{model.safe ? <CheckCircle2 /> : <AlertTriangle />}</div><div><strong>{model.safe ? 'A safe sequence exists' : 'No safe sequence exists'}</strong><p>{model.safe ? 'The system can satisfy every remaining claim without entering deadlock.' : 'At least one process cannot complete with the currently available resources.'}</p>{model.safe && <div className="sequence">{model.sequence.map((pid, i) => <span key={`${pid}-${i}`}>P{pid}{i < model.sequence.length - 1 && <i>→</i>}</span>)}</div>}</div></div>
    </Panel>
  </div>
}

function Matrix({ title, matrix, readOnly = false, onChange }: { title: string; matrix: number[][]; readOnly?: boolean; onChange?: (row: number, column: number, value: number) => void }) {
  const resources = matrix[0]?.length ?? 0
  return <Panel title={title}><div className="matrix-table"><div className="matrix-row matrix-head"><span />{Array.from({ length: resources }, (_, i) => <b key={i}>R{i}</b>)}</div>{matrix.map((row, r) => <div className="matrix-row" key={r}><b>P{r}</b>{row.map((value, c) => readOnly ? <span key={c}>{value}</span> : <input key={c} type="number" min="0" value={value} onChange={(e) => onChange?.(r, c, +e.target.value)} />)}</div>)}</div></Panel>
}
