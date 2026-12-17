import { useEffect, useState } from 'react'
import ShellLayout, { navItems, type PageId } from './components/ShellLayout'
import { Toast, type ToastState } from './components/Ui'
import Dashboard from './pages/Dashboard'
import Processes from './pages/Processes'
import Scheduling from './pages/Scheduling'
import Memory from './pages/Memory'
import Files from './pages/Files'
import Deadlock from './pages/Deadlock'
import Terminal from './pages/Terminal'
import { api } from './services/api'

const validPages = new Set(navItems.map((item) => item.id))
const pageFromHash = (): PageId => {
  const value = location.hash.replace('#/', '') as PageId
  return validPages.has(value) ? value : 'dashboard'
}

export default function App() {
  const [page, setPage] = useState<PageId>(pageFromHash)
  const [online, setOnline] = useState(false)
  const [toast, setToast] = useState<ToastState>(null)
  const notify = (type: 'success' | 'error', message: string) => {
    setToast({ type, message })
    window.setTimeout(() => setToast(null), 3800)
  }

  useEffect(() => {
    const change = () => setPage(pageFromHash())
    addEventListener('hashchange', change)
    if (!location.hash) history.replaceState(null, '', '#/dashboard')
    return () => removeEventListener('hashchange', change)
  }, [])

  useEffect(() => {
    let active = true
    const check = () => api.health().then(() => active && setOnline(true)).catch(() => active && setOnline(false))
    check()
    const timer = window.setInterval(check, 8000)
    return () => { active = false; clearInterval(timer) }
  }, [])

  const navigate = (next: PageId) => { location.hash = `/${next}` }
  const props = { notify }
  const screens: Record<PageId, React.ReactNode> = {
    dashboard: <Dashboard {...props} />,
    processes: <Processes {...props} />,
    scheduling: <Scheduling {...props} />,
    memory: <Memory {...props} />,
    files: <Files {...props} />,
    deadlock: <Deadlock {...props} />,
    terminal: <Terminal {...props} />,
  }

  return <><ShellLayout page={page} onNavigate={navigate} online={online}>{screens[page]}</ShellLayout><Toast toast={toast} onClose={() => setToast(null)} /></>
}

export type PageProps = { notify: (type: 'success' | 'error', message: string) => void }
