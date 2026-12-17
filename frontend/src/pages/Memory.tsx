import { useCallback, useEffect, useState } from 'react'
import { Blocks, Eraser, Plus } from 'lucide-react'
import type { PageProps } from '../App'
import { Empty, Loading, Panel } from '../components/Ui'
import { api } from '../services/api'
import type { MemoryState, Process } from '../types'

export default function Memory({ notify }: PageProps) {
  const [memory, setMemory] = useState<MemoryState | null>(null)
  const [processes, setProcesses] = useState<Process[]>([])
  const [pid, setPid] = useState(0)
  const [bytes, setBytes] = useState(128)
  const [strategy, setStrategy] = useState('first')
  const load = useCallback(async () => { try { const [m, p] = await Promise.all([api.memory(), api.processes()]); setMemory(m); setProcesses(p); if (!pid) setPid(p.find((x) => x.state !== 'Terminated' && !x.memoryBytes)?.pid ?? 0) } catch (e) { notify('error', (e as Error).message) } }, [notify, pid])
  useEffect(() => { void load() }, [load])
  const allocate = async (e: React.FormEvent) => { e.preventDefault(); try { setMemory(await api.allocate(pid, bytes, strategy)); await load(); notify('success', `${bytes} bytes allocated to P${pid}`) } catch (err) { notify('error', (err as Error).message) } }
  const release = async (owner: number) => { try { setMemory(await api.deallocate(owner)); await load(); notify('success', `P${owner} memory released`) } catch (err) { notify('error', (err as Error).message) } }
  if (!memory) return <Loading />
  return <div className="page-stack">
    <div className="section-intro"><div><span className="kicker">CONTIGUOUS ALLOCATION</span><h2>Memory management</h2><p>Visualize first, best, and worst-fit decisions made by the C++ allocator.</p></div><div className="mini-stat"><strong>{Math.round(memory.used / memory.total * 100)}%</strong><span>utilized</span></div></div>
    <div className="memory-kpis"><div><span>Total capacity</span><strong>{memory.total} B</strong></div><div><span>Allocated</span><strong>{memory.used} B</strong></div><div><span>Available</span><strong>{memory.available} B</strong></div><div><span>External fragmentation</span><strong>{memory.externalFragmentation} B</strong></div></div>
    <Panel title="Physical memory map" subtitle="Click an allocated block to release it">
      <div className="memory-visual">{memory.blocks.map((block) => <button disabled={block.pid === null} onClick={() => block.pid !== null && void release(block.pid)} key={block.start} className={block.pid === null ? 'free-block' : `used-block block-${block.pid % 6}`} style={{ flexBasis: `${Math.max(5, block.size / memory.total * 100)}%` }}><span>{block.pid === null ? 'FREE' : `P${block.pid}`}</span><strong>{block.size} B</strong><small>{block.start}–{block.end}</small></button>)}</div>
      <div className="memory-ruler"><span>0</span><span>{memory.total} bytes</span></div>
    </Panel>
    <Panel title="Allocate memory" subtitle="Assign one contiguous region to an active process">
      <form className="form-grid memory-form" onSubmit={allocate}><label><span>Process</span><select value={pid} onChange={(e) => setPid(+e.target.value)}><option value="0">Select process</option>{processes.filter((p) => p.state !== 'Terminated' && !p.memoryBytes).map((p) => <option key={p.pid} value={p.pid}>P{p.pid} · {p.name}</option>)}</select></label><label><span>Bytes</span><input type="number" min="1" max={memory.total} value={bytes} onChange={(e) => setBytes(+e.target.value)} /></label><label><span>Fit strategy</span><select value={strategy} onChange={(e) => setStrategy(e.target.value)}><option value="first">First Fit</option><option value="best">Best Fit</option><option value="worst">Worst Fit</option></select></label><button className="button primary" disabled={!pid}><Plus size={16} /> Allocate</button></form>
    </Panel>
    <Panel title="Allocation ledger">{memory.blocks.filter((b) => b.pid !== null).length === 0 ? <Empty>No process owns memory.</Empty> : <div className="allocation-list">{memory.blocks.filter((b) => b.pid !== null).map((block) => <div key={block.start}><div className={`block-swatch block-${block.pid! % 6}`}><Blocks size={16} /></div><span><strong>P{block.pid}</strong> addresses {block.start}–{block.end}</span><b>{block.size} B</b><button onClick={() => void release(block.pid!)}><Eraser size={15} /> Release</button></div>)}</div>}</Panel>
  </div>
}
