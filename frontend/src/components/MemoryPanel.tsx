import { useEffect, useRef, useState } from 'react';
import type { EvidenceBundle, LineageView, MemoryCandidate, MemoryRecord, MemoryView, SceneState } from '../../../contracts/v1/types';
import { canRead } from '../api/projection';
import { ApiFailure } from '../api/client';
import { asFailure, CommandResult, Empty, encoded, ErrorNotice, EvidenceLinks, JsonCommand, JsonData, useCommand, useRemote, type PanelProps } from './shared';
const candidateFields = ['scope', 'kind', 'tier', 'claim', 'attribution', 'confidence', 'inferred', 'source_refs', 'requested_restriction', 'occurred_at', 'observed_at', 'valid_from', 'valid_to'];
function correction(record: MemoryRecord): MemoryCandidate { return { scope: record.scope, kind: record.kind, tier: record.tier, claim: record.claim, attribution: record.attribution, confidence: record.confidence, inferred: record.inferred, source_refs: record.source_refs, requested_restriction: record.requested_restriction, occurred_at: record.occurred_at, observed_at: record.observed_at, valid_from: record.valid_from, ...(record.valid_to ? { valid_to: record.valid_to } : {}) }; }

export function MemoryPanel({ api, state, onRefresh, disabled }: PanelProps) {
  const [id, setId] = useState(''), [selected, setSelected] = useState(''), [version, setVersion] = useState(0), [showLineage, setShowLineage] = useState(false), [confirmDelete, setConfirmDelete] = useState(false);
  const [sceneId, setSceneId] = useState(state.snapshot.scenes[0]?.scope.scene_id ?? state.session.allowed_scenes[0] ?? '');
  const [query, setQuery] = useState(''), [bundle, setBundle] = useState<EvidenceBundle>(), [searchError, setSearchError] = useState<ApiFailure>(), [searching, setSearching] = useState(false);
  const searchRequest = useRef<AbortController | undefined>(undefined);
  useEffect(() => () => searchRequest.current?.abort(), []);
  const loadedScope = state.snapshot.scenes.find(scene => scene.scope.scene_id === sceneId)?.scope;
  const scene = useRemote<SceneState>(api, sceneId && !loadedScope ? `/scenes/${encoded(sceneId)}` : null);
  const scope = loadedScope ?? scene.data?.scope;
  const remote = useRemote<MemoryView>(api, selected ? `/memories/${encoded(selected)}` : null, `${version}:${state.memories[selected]?.revision ?? ''}`);
  const record = remote.data && canRead(state.session, remote.data.scope.scene_id) ? remote.data : undefined;
  const lineage = useRemote<LineageView>(api, showLineage && record ? `/memories/${encoded(record.memory_id)}/lineage` : null, record?.revision ?? '');
  const refresh = async () => { setVersion(value => value + 1); setConfirmDelete(false); await onRefresh(); };
  const command = useCommand(api, refresh);
  const now = new Date().toISOString();
  const proposal: MemoryCandidate | undefined = scope ? { scope, kind: 'attributed_fact', tier: 'active', claim: '', attribution: [], confidence: 0.5, inferred: true, source_refs: [], requested_restriction: { allowed_audiences: [scope.scene_id], allowed_uses: ['recall'] }, occurred_at: now, observed_at: now, valid_from: now } : undefined;
  const search = async () => {
    if (!scope || !query.trim()) return;
    searchRequest.current?.abort(); const request = new AbortController(); searchRequest.current = request;
    setBundle(undefined); setSearchError(undefined); setSearching(true);
    try { const result = await api.search<EvidenceBundle>({ scope, text: query, use: 'recall', limit: 20, echo_depth: 1, echo_items: 8 }, request.signal); if (!request.signal.aborted) setBundle(result); }
    catch (cause) { if (!request.signal.aborted) setSearchError(asFailure(cause)); }
    finally { if (!request.signal.aborted) setSearching(false); }
  };
  return <section aria-labelledby="memory-title"><h2 id="memory-title">Memory and provenance</h2><p className="muted">Current document authority controls visibility, status and provenance. Search scores do not establish truth.</p>
    <div className="grid"><article className="card"><h3>Inspect a memory</h3><form onSubmit={event => { event.preventDefault(); setSelected(id.trim()); setVersion(value => value + 1); setShowLineage(false); setConfirmDelete(false); }}><label htmlFor="memory-id">Memory ID</label><input id="memory-id" value={id} maxLength={512} required onChange={event => setId(event.target.value)} /><button type="submit">Inspect memory</button></form>
      {remote.loading && <p role="status">Loading authorized memory…</p>}<ErrorNotice error={remote.error} />
      {record && <section className="memory-detail"><header className="card-header"><h3>{record.memory_id}</h3><span className={`badge ${record.status}`}>{record.status}</span></header><p className="muted">Scope {record.scope.scene_id} · revision {record.revision}</p>{record.status === 'deleted' ? <p>Content removed at {record.deleted_at}. This view is a tombstone; claim and source details are absent.</p> : <><p className="literal">{record.claim}</p><dl className="readout"><dt>Kind / tier</dt><dd>{record.kind} / {record.tier}</dd><dt>Confidence / inferred</dt><dd>{record.confidence} / {String(record.inferred)}</dd><dt>Attributed to</dt><dd>{record.attribution.join(', ') || 'No attribution supplied'}</dd><dt>Allowed audiences</dt><dd>{record.restriction.allowed_audiences.join(', ')}</dd><dt>Allowed uses</dt><dd>{record.restriction.allowed_uses.join(', ')}</dd><dt>Valid from / to</dt><dd>{record.valid_from} / {record.valid_to ?? 'No end supplied'}</dd><dt>Root sources</dt><dd>{record.root_source_ids.join(', ')}</dd></dl><EvidenceLinks api={api} refs={record.source_refs} />
        {state.session.role !== 'viewer' && <JsonCommand key={`correct:${record.memory_id}`} api={api} onRefresh={refresh} disabled={disabled} title="Correct memory" path={`/memories/${encoded(record.memory_id)}/corrections`} revision={record.revision} initial={correction(record)} allowed={candidateFields} />}
        {state.session.role === 'admin' && <div className="editor"><label><span><input type="checkbox" checked={confirmDelete} onChange={event => setConfirmDelete(event.target.checked)} /> I understand deletion removes this claim and creates a tombstone.</span></label><button type="button" disabled={disabled || !confirmDelete || command.busy || command.uncertain} onClick={() => void command.run(`/memories/${encoded(record.memory_id)}`, 'DELETE', undefined, record.revision)}>Delete memory</button><CommandResult command={command} /></div>}
      </>}
      <button type="button" aria-expanded={showLineage} onClick={() => setShowLineage(!showLineage)}>Inspect lineage</button>{showLineage && <><p className="muted">Only currently authorized nodes and references are returned.</p>{lineage.loading && <p role="status">Loading lineage…</p>}<ErrorNotice error={lineage.error} />{lineage.data && <><p>{lineage.data.truncated ? 'Lineage is truncated by the server bound.' : 'Lineage within the requested server bound.'}</p><JsonData value={lineage.data} /></>}</>}
      </section>}
    </article><article className="card"><h3>Search permitted evidence</h3><form onSubmit={event => { event.preventDefault(); void search(); }}><label>Search scene<select value={sceneId} onChange={event => { searchRequest.current?.abort(); setSceneId(event.target.value); setBundle(undefined); setSearchError(undefined); setSearching(false); }}>{state.session.allowed_scenes.map(value => <option key={value} value={value}>{value}</option>)}</select></label><label>Search text<input value={query} required maxLength={8192} onChange={event => setQuery(event.target.value)} /></label><button type="submit" disabled={searching || !scope}>Search memory</button></form><ErrorNotice error={scene.error} /><ErrorNotice error={searchError} />{searching && <p role="status">Searching authorized evidence…</p>}{bundle && <><p className="muted">Checked {bundle.checked_at}</p>{bundle.degraded.length > 0 && <p role="status" className="notice">Degraded search: {bundle.degraded.join(', ')}. This result may omit unavailable retrieval stages.</p>}{bundle.items.length === 0 && <Empty>No authorized matches in this result.</Empty>}{bundle.items.map(item => <div className="message" key={item.memory.memory_id}><p><span className={`badge ${item.memory.status}`}>{item.memory.status}</span> {item.memory.kind} · {item.association}</p><p className="literal">{item.excerpt}</p><p className="muted">Scope {item.memory.scope.scene_id} · score {item.score}</p><button type="button" onClick={() => { setId(item.memory.memory_id); setSelected(item.memory.memory_id); setVersion(value => value + 1); setShowLineage(false); }}>Inspect {item.memory.memory_id}</button></div>)}</>}
      {state.session.role !== 'viewer' && proposal && <JsonCommand key={`propose:${scope?.scene_id}`} api={api} onRefresh={refresh} disabled={disabled} title="Propose memory" path="/memories" initial={proposal} allowed={candidateFields} />}
    </article></div>
  </section>;
}
