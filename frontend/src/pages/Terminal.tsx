import { useEffect, useRef, useState } from 'react'
import { CornerDownLeft, TerminalSquare, Trash2 } from 'lucide-react'
import type { PageProps } from '../App'
import { Panel } from '../components/Ui'
import { api } from '../services/api'

type Line = { kind: 'command' | 'output' | 'error'; text: string }
const welcome: Line[] = [{ kind: 'output', text: "MiniOS Web Terminal v1.0\nConnected to the C++ shell. Type 'help' to begin." }]
export default function Terminal({ notify }: PageProps) {
  const [lines, setLines] = useState<Line[]>(welcome)
  const [command, setCommand] = useState('')
  const [history, setHistory] = useState<string[]>([])
  const [historyIndex, setHistoryIndex] = useState(-1)
  const [busy, setBusy] = useState(false)
  const bottom = useRef<HTMLDivElement>(null)
  const input = useRef<HTMLInputElement>(null)
  useEffect(() => bottom.current?.scrollIntoView({ behavior: 'smooth' }), [lines])
  const execute = async (event: React.FormEvent) => { event.preventDefault(); const value = command.trim(); if (!value || busy) return; setCommand(''); setLines((old) => [...old, { kind: 'command', text: value }]); setHistory((old) => [value, ...old.filter((x) => x !== value)].slice(0, 50)); setHistoryIndex(-1); setBusy(true); try { const result = await api.terminal(value); setLines((old) => [...old, { kind: 'output', text: result.output || '(command completed)' }]) } catch (e) { const message = (e as Error).message; setLines((old) => [...old, { kind: 'error', text: message }]); notify('error', message) } finally { setBusy(false); input.current?.focus() } }
  const keyDown = (event: React.KeyboardEvent<HTMLInputElement>) => { if (event.key !== 'ArrowUp' && event.key !== 'ArrowDown') return; event.preventDefault(); const next = event.key === 'ArrowUp' ? Math.min(history.length - 1, historyIndex + 1) : Math.max(-1, historyIndex - 1); setHistoryIndex(next); setCommand(next < 0 ? '' : history[next]) }
  return <div className="page-stack terminal-page">
    <div className="section-intro"><div><span className="kicker">DIRECT CORE ACCESS</span><h2>MiniOS terminal</h2><p>Commands are parsed only by the embedded MiniOS shell—never by Windows.</p></div><button className="button secondary" onClick={() => setLines(welcome)}><Trash2 size={15} /> Clear output</button></div>
    <Panel title="Terminal session" subtitle="Shared state with every dashboard module" action={<span className="terminal-secure"><TerminalSquare size={14} /> SANDBOXED COMMAND SET</span>}>
      <div className="terminal-window" onClick={() => input.current?.focus()}><div className="terminal-lines">{lines.map((line, i) => <div className={`terminal-line ${line.kind}`} key={i}>{line.kind === 'command' && <span className="prompt">MiniOS:/&gt;</span>}<pre>{line.text}</pre></div>)}{busy && <div className="terminal-line output"><pre>Processing…</pre></div>}<div ref={bottom} /></div><form className="terminal-input" onSubmit={execute}><span>MiniOS:/&gt;</span><input ref={input} autoFocus value={command} onChange={(e) => setCommand(e.target.value)} onKeyDown={keyDown} autoComplete="off" spellCheck={false} aria-label="MiniOS command" placeholder="enter command" /><button aria-label="Execute command"><CornerDownLeft size={16} /></button></form></div>
      <div className="command-hints"><span>Try:</span>{['help', 'systeminfo', 'ps', 'schedule rr 2', 'memory', 'deadlock check'].map((item) => <button key={item} onClick={() => { setCommand(item); input.current?.focus() }}>{item}</button>)}</div>
    </Panel>
  </div>
}
