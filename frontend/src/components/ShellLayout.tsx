import { useState, type ReactNode } from 'react'
import {
  Activity, Blocks, Cpu, Database, FolderTree, Gauge, Menu, ShieldCheck,
  TerminalSquare, X,
} from 'lucide-react'

export const navItems = [
  { id: 'dashboard', label: 'Overview', icon: Gauge },
  { id: 'processes', label: 'Processes', icon: Activity },
  { id: 'scheduling', label: 'CPU Scheduling', icon: Cpu },
  { id: 'memory', label: 'Memory', icon: Blocks },
  { id: 'files', label: 'File System', icon: FolderTree },
  { id: 'deadlock', label: 'Deadlocks', icon: ShieldCheck },
  { id: 'terminal', label: 'Terminal', icon: TerminalSquare },
] as const

export type PageId = typeof navItems[number]['id']

export default function ShellLayout({ page, onNavigate, online, children }: {
  page: PageId
  onNavigate: (page: PageId) => void
  online: boolean
  children: ReactNode
}) {
  const [open, setOpen] = useState(false)
  const active = navItems.find((item) => item.id === page)!

  const navigate = (id: PageId) => {
    onNavigate(id)
    setOpen(false)
  }

  return (
    <div className="app-shell">
      {open && <button className="mobile-scrim" aria-label="Close menu" onClick={() => setOpen(false)} />}
      <aside className={`sidebar ${open ? 'sidebar-open' : ''}`}>
        <div className="brand">
          <div className="brand-mark"><Database size={20} /></div>
          <div><strong>MiniOS</strong><span>Systems Laboratory</span></div>
          <button className="icon-button mobile-only" onClick={() => setOpen(false)} aria-label="Close navigation"><X size={18} /></button>
        </div>
        <nav className="nav-list" aria-label="Main navigation">
          {navItems.map(({ id, label, icon: Icon }) => (
            <button key={id} className={page === id ? 'nav-item active' : 'nav-item'} onClick={() => navigate(id)}>
              <Icon size={18} strokeWidth={1.8} /><span>{label}</span>
            </button>
          ))}
        </nav>
        <div className="sidebar-foot">
          <div className="status-line"><span className={`status-dot ${online ? 'online' : 'offline'}`} /> C++ core {online ? 'online' : 'offline'}</div>
          <span>Local session · Port 8080</span>
        </div>
      </aside>
      <main className="main-area">
        <header className="topbar">
          <button className="icon-button mobile-only" onClick={() => setOpen(true)} aria-label="Open navigation"><Menu size={20} /></button>
          <div><span className="eyebrow">MINIOS / LAB</span><h1>{active.label}</h1></div>
          <div className={`connection-pill ${online ? 'connected' : ''}`}><span />{online ? 'Core connected' : 'Core unavailable'}</div>
        </header>
        <div className="content">{children}</div>
      </main>
    </div>
  )
}
