import { useEffect, useRef, useState, type ReactNode } from 'react';
import type { EvidenceRef, EvidenceView, Page } from '../../../contracts/v1/types';
import { ApiClient, ApiFailure, isRecord } from '../api/client';
import type { ControlState } from '../api/projection';
export interface PanelProps { api: ApiClient; state: ControlState; onRefresh: () => Promise<void> | void; disabled?: boolean; }
export const encoded = (id: string) => encodeURIComponent(id);
export const asFailure = (error: unknown): ApiFailure => error instanceof ApiFailure ? error : new ApiFailure(0, 'CLIENT_ERROR', 'The operation could not be completed safely.');
export function ErrorNotice({ error }: { error?: ApiFailure }) { return error ? <div role="alert" className="notice error"><strong>{error.code}</strong><p>{error.message}</p>{error.currentRevision && <p>Current revision: <code>{error.currentRevision}</code>. Refresh, review the current state and explicitly submit again.</p>}</div> : null; }
export function JsonData({ value }: { value: unknown }) { return <pre className="record">{JSON.stringify(value, null, 2)}</pre>; }
export function Empty({ children = 'No records are available for this authorized view.' }: { children?: ReactNode }) { return <p className="empty">{children}</p>; }

export function useRemote<T>(api: ApiClient, path: string | null, version: string | number = 0): { key: string; data?: T; error?: ApiFailure; loading: boolean } {
  const key = `${path ?? ''}|${version}|${api.session?.principal_id ?? ''}|${api.session?.policy_revision ?? ''}`;
  const [result, setResult] = useState<{ key: string; data?: T; error?: ApiFailure; loading: boolean }>({ key, loading: Boolean(path) });
  useEffect(() => {
    if (!path) { setResult({ key, loading: false }); return; }
    const controller = new AbortController(); setResult({ key, loading: true });
    void api.request<T>(path, { signal: controller.signal }).then(data => { if (!controller.signal.aborted) setResult({ key, data, loading: false }); }).catch((error: unknown) => { if (!controller.signal.aborted) setResult({ key, error: asFailure(error), loading: false }); });
    return () => controller.abort();
  }, [api, path, key]);
  return result.key === key ? result : { key, loading: Boolean(path) };
}
interface Attempt { path: string; method: string; body: unknown; revision?: string; }
export function useCommand(api: ApiClient, onRefresh: PanelProps['onRefresh']) {
  const [busy, setBusy] = useState(false), [error, setError] = useState<ApiFailure>(), [notice, setNotice] = useState(''), [uncertain, setUncertain] = useState(false);
  const attempt = useRef<Attempt | undefined>(undefined), lock = useRef(false);
  const execute = async (value: Attempt) => {
    if (lock.current) return; lock.current = true; setBusy(true); setError(undefined); setNotice(''); attempt.current = value;
    try { await api.command(value.path, value.method, value.body, value.revision); setUncertain(false); attempt.current = undefined; setNotice('Command committed. Displayed state is refreshed from the authority.'); await onRefresh(); }
    catch (cause) { const failure = asFailure(cause); setError(failure); setUncertain(failure.retryable || failure.code === 'IDEMPOTENCY_RESULT_REDACTED' || failure.code === 'IDEMPOTENCY_EXPIRED'); }
    finally { lock.current = false; setBusy(false); }
  };
  return { busy, error, notice, uncertain, run: (path: string, method: string, body: unknown, revision?: string) => uncertain ? Promise.resolve() : execute({ path, method, body, revision }), retry: () => attempt.current ? execute(attempt.current) : Promise.resolve() };
}
export function CommandResult({ command }: { command: ReturnType<typeof useCommand> }) {
  return <><ErrorNotice error={command.error} />{command.notice && <p role="status" className="notice">{command.notice}</p>}{command.uncertain && <div className="notice"><p>The result is uncertain. Review current state or retry this exact command. Its payload and idempotency key are retained in memory.</p><button type="button" disabled={command.busy} onClick={() => void command.retry()}>Retry same command</button></div>}</>;
}
export function parseObject(text: string, allowed?: string[]): Record<string, unknown> {
  if (text.length > 1048576) throw new ApiFailure(0, 'INVALID_INPUT', 'JSON exceeds the request limit.');
  let value: unknown; try { value = JSON.parse(text); } catch { throw new ApiFailure(0, 'INVALID_INPUT', 'Enter valid JSON.'); }
  if (!isRecord(value) || (allowed && Object.keys(value).some(key => !allowed.includes(key)))) throw new ApiFailure(0, 'INVALID_INPUT', 'JSON must be an object containing only the documented input fields.');
  const depth = (item: unknown, level: number): void => { if (level > 32) throw new ApiFailure(0, 'INVALID_INPUT', 'JSON is nested too deeply.'); if (typeof item === 'object' && item !== null) Object.values(item).forEach(child => depth(child, level + 1)); }; depth(value, 0);
  return value;
}
export function JsonCommand({ api, onRefresh, title, path, initial, revision, method = 'POST', disabled, allowed }: Pick<PanelProps, 'api' | 'onRefresh' | 'disabled'> & { title: string; path: string; initial: unknown; revision?: string; method?: string; allowed: string[] }) {
  const [text, setText] = useState(() => JSON.stringify(initial, null, 2)), [baseRevision] = useState(revision), [error, setError] = useState<ApiFailure>(); const command = useCommand(api, onRefresh);
  return <details className="editor"><summary>{title}</summary><form onSubmit={event => { event.preventDefault(); try { const body = parseObject(text, allowed); setError(undefined); void command.run(path, method, body, baseRevision); } catch (cause) { setError(asFailure(cause)); } }}><label>{title} JSON<textarea value={text} maxLength={1048576} rows={12} spellCheck={false} onChange={event => setText(event.target.value)} disabled={disabled || command.busy || command.uncertain} /></label><p className="muted">Only documented input fields are accepted. The server validates authority, evidence, budgets and every value.</p>{baseRevision && <p>Draft precondition revision <code>{baseRevision}</code>{revision !== baseRevision && ' · New state is available. Refresh and review before submitting.'}</p>}<button disabled={disabled || command.busy || command.uncertain} type="submit">{title}</button><ErrorNotice error={error} /><CommandResult command={command} /></form></details>;
}

export function EvidenceLinks({ refs, api }: { refs: EvidenceRef[]; api: ApiClient }) {
  const [selected, setSelected] = useState<EvidenceRef>();
  const path = selected ? `/evidence/${encoded(selected.kind)}/${encoded(selected.id)}?revision=${encoded(selected.revision)}` : null;
  const result = useRemote<EvidenceView>(api, path);
  return <div className="evidence"><span className="muted">Supporting evidence</span>{refs.length === 0 ? <Empty>No supporting references.</Empty> : <ul>{refs.map((ref, index) => <li key={`${ref.kind}:${ref.id}:${ref.revision}:${index}`}><button className="link" type="button" onClick={() => setSelected(ref)}>{ref.kind}: {ref.id} · r{ref.revision}</button></li>)}</ul>}{selected && <div className="evidence-detail"><button type="button" onClick={() => setSelected(undefined)}>Close evidence</button>{result.loading && <p role="status">Loading authorized evidence…</p>}<ErrorNotice error={result.error} />{result.data && <><p>Evidence state: {result.data.state}</p><JsonData value={result.data} /></>}</div>}</div>;
}

export function PageRecords<T>({ api, path, label, renderItem }: { api: ApiClient; path: string; label: string; renderItem?: (item: T, index: number) => ReactNode }) {
  const context = JSON.stringify([path, api.session?.principal_id, api.session?.policy_revision, api.session?.role]);
  const [page, setPage] = useState<{ context: string; cursor?: string; earlier: T[] }>({ context, earlier: [] });
  const current: typeof page = page.context === context ? page : { context, earlier: [] };
  const route = `${path}${path.includes('?') ? '&' : '?'}limit=50${current.cursor ? `&cursor=${encoded(current.cursor)}` : ''}`;
  const result = useRemote<Page<T>>(api, route);
  useEffect(() => { setPage(previous => previous.context === context ? previous : { context, earlier: [] }); }, [context]);
  const rows = [...current.earlier, ...(result.data?.items ?? [])];
  return <section className="paged"><h3>{label}</h3>{result.loading && <p role="status">Loading {label.toLowerCase()}…</p>}<ErrorNotice error={result.error} />{result.data && rows.length === 0 && <Empty />}{rows.map((item, index) => <div className="page-row" key={index}>{renderItem ? renderItem(item, index) : <JsonData value={item} />}</div>)}{result.data?.next_cursor && rows.length < 500 && <button type="button" disabled={result.loading} onClick={() => { setPage({ context, earlier: rows, cursor: result.data?.next_cursor }); }}>Load more {label.toLowerCase()}</button>}{rows.length >= 500 && <p>View limit reached. Narrow the scene or state filter before continuing.</p>}</section>;
}
