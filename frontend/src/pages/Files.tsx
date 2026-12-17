import { useCallback, useEffect, useState } from 'react'
import { ChevronRight, File, FilePlus2, Folder, FolderPlus, PenLine, Save, Trash2 } from 'lucide-react'
import type { PageProps } from '../App'
import { Empty, Loading, Panel } from '../components/Ui'
import { api } from '../services/api'
import type { FileEntry, FileNode, FilesState } from '../types'

function TreeNode({ node, onOpen, depth = 0 }: { node: FileNode; onOpen: (path: string) => void; depth?: number }) {
  return <div>{<button className="tree-node" style={{ paddingLeft: `${depth * 14 + 8}px` }} onClick={() => node.directory && onOpen(node.path)}>{node.directory ? <Folder size={15} /> : <File size={15} />}<span>{node.name}</span></button>}{node.directory && node.children?.map((child) => <TreeNode key={child.path} node={child} onOpen={onOpen} depth={depth + 1} />)}</div>
}

export default function Files({ notify }: PageProps) {
  const [state, setState] = useState<FilesState | null>(null)
  const [selected, setSelected] = useState<FileEntry | null>(null)
  const [content, setContent] = useState('')
  const [newName, setNewName] = useState('')
  const load = useCallback(async (path?: string) => { try { setState(await api.files(path)); setSelected(null); setContent('') } catch (e) { notify('error', (e as Error).message) } }, [notify])
  useEffect(() => { void load('/') }, [load])
  const open = async (entry: FileEntry) => { if (entry.directory) { await load(entry.path); return } setSelected(entry); try { const result = await api.fileAction({ action: 'read', path: entry.path }); setContent(result.content) } catch (e) { notify('error', (e as Error).message) } }
  const create = async (type: 'file' | 'directory') => { const name = prompt(`New ${type} name`); if (!name || !state) return; const path = state.path === '/' ? `/${name}` : `${state.path}/${name}`; try { await api.createEntry(path, type); await load(state.path); notify('success', `${type} created`) } catch (e) { notify('error', (e as Error).message) } }
  const save = async (append = false) => { if (!selected || !state) return; try { await api.fileAction({ action: 'write', path: selected.path, content, append }); await load(state.path); notify('success', append ? 'Text appended' : 'File saved') } catch (e) { notify('error', (e as Error).message) } }
  const remove = async (entry: FileEntry) => { if (!confirm(`Delete ${entry.name}?`)) return; try { await api.deleteEntry(entry.path); await load(state!.path); notify('success', 'Entry deleted') } catch (e) { notify('error', (e as Error).message) } }
  const rename = async () => { if (!selected || !newName) return; try { await api.fileAction({ action: 'rename', path: selected.path, newName }); await load(state!.path); setNewName(''); notify('success', 'Entry renamed') } catch (e) { notify('error', (e as Error).message) } }
  if (!state) return <Loading />
  const crumbs = state.path === '/' ? [] : state.path.split('/').filter(Boolean)
  return <div className="page-stack">
    <div className="section-intro"><div><span className="kicker">VIRTUAL FILE SYSTEM</span><h2>File explorer</h2><p>In-memory paths only. No operation touches the Windows filesystem.</p></div><div className="toolbar"><button className="button secondary" onClick={() => void create('directory')}><FolderPlus size={16} /> New folder</button><button className="button primary" onClick={() => void create('file')}><FilePlus2 size={16} /> New file</button></div></div>
    <div className="files-layout">
      <Panel title="Hierarchy" className="tree-panel"><div className="tree"><TreeNode node={state.tree} onOpen={(p) => void load(p)} /></div></Panel>
      <Panel title="Directory" subtitle={`${state.entries.length} entries`} className="directory-panel">
        <div className="breadcrumbs"><button onClick={() => void load('/')}>root</button>{crumbs.map((part, i) => <span key={i}><ChevronRight size={13} /><button onClick={() => void load('/' + crumbs.slice(0, i + 1).join('/'))}>{part}</button></span>)}</div>
        {state.entries.length === 0 ? <Empty>This directory is empty.</Empty> : <div className="file-grid">{state.entries.map((entry) => <div role="button" tabIndex={0} key={entry.path} className={selected?.path === entry.path ? 'file-card selected' : 'file-card'} onClick={() => void open(entry)} onDoubleClick={() => entry.directory && void load(entry.path)} onKeyDown={(e) => e.key === 'Enter' && void open(entry)}><div className="file-icon">{entry.directory ? <Folder /> : <File />}</div><span>{entry.name}</span><small>{entry.directory ? 'Directory' : `${entry.size} bytes`}</small><button className="file-delete" aria-label={`Delete ${entry.name}`} onClick={(e) => { e.stopPropagation(); void remove(entry) }}><Trash2 size={14} /></button></div>)}</div>}
      </Panel>
    </div>
    {selected && !selected.directory && <Panel title={`Editing ${selected.name}`} subtitle="Contents remain in simulated memory"><textarea className="editor" value={content} onChange={(e) => setContent(e.target.value)} spellCheck={false} /><div className="editor-actions"><div className="rename-control"><input placeholder="New filename" value={newName} onChange={(e) => setNewName(e.target.value)} /><button className="button secondary" disabled={!newName} onClick={() => void rename()}><PenLine size={15} /> Rename</button></div><button className="button secondary" onClick={() => void save(true)}>Append editor text</button><button className="button primary" onClick={() => void save(false)}><Save size={15} /> Save</button></div></Panel>}
  </div>
}
