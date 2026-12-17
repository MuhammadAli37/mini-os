import type { ReactNode } from 'react'
import { AlertTriangle, CheckCircle2, LoaderCircle, X } from 'lucide-react'

export function Panel({ title, subtitle, action, children, className = '' }: { title: string; subtitle?: string; action?: ReactNode; children: ReactNode; className?: string }) {
  return <section className={`panel ${className}`}><div className="panel-head"><div><h2>{title}</h2>{subtitle && <p>{subtitle}</p>}</div>{action}</div>{children}</section>
}

export function StatCard({ label, value, detail, icon, tone = 'cyan' }: { label: string; value: string | number; detail: string; icon: ReactNode; tone?: string }) {
  return <article className={`stat-card tone-${tone}`}><div className="stat-icon">{icon}</div><div><span>{label}</span><strong>{value}</strong><small>{detail}</small></div></article>
}

export function Loading({ label = 'Synchronizing with C++ core' }: { label?: string }) {
  return <div className="loading"><LoaderCircle className="spin" size={22} /><span>{label}</span></div>
}

export function Empty({ children }: { children: ReactNode }) { return <div className="empty-state">{children}</div> }

export type ToastState = { type: 'success' | 'error'; message: string } | null
export function Toast({ toast, onClose }: { toast: ToastState; onClose: () => void }) {
  if (!toast) return null
  return <div className={`toast ${toast.type}`} role="status">{toast.type === 'success' ? <CheckCircle2 size={18} /> : <AlertTriangle size={18} />}<span>{toast.message}</span><button onClick={onClose}><X size={16} /></button></div>
}

export function StateBadge({ state }: { state: string }) { return <span className={`state-badge state-${state.toLowerCase()}`}>{state}</span> }
