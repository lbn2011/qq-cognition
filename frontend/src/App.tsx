import { useEffect, useState, useSyncExternalStore } from 'react';
import type { DeliveryIntent } from '../../contracts/v1/types';
import { ApiClient } from './api/client';
import { ControlController } from './api/lifecycle';
import { ScenePanel } from './components/ScenePanel';
import { MemoryPanel } from './components/MemoryPanel';
import { OperationsPanel } from './components/OperationsPanel';
import { EvolutionPanel } from './components/EvolutionPanel';
import { Empty, ErrorNotice, PageRecords } from './components/shared';

export function ReceiptList({ deliveries }: { deliveries: DeliveryIntent[] }) {
  return <section aria-label="Delivery receipts"><p className="muted">Platform acceptance is not proof of human visibility. Unknown outcomes remain uncertain; cancellation cannot retract a visible message.</p>{deliveries.length === 0 && <Empty>No delivery intents in this view.</Empty>}{deliveries.map(delivery => <article className="card" key={delivery.intent_id}>
    <header className="card-header"><h3>{delivery.intent_id}</h3><span className={`badge ${delivery.state}`}>{delivery.state}</span></header>
    <p>{delivery.draft.summary}</p><p className="muted">Scene {delivery.draft.scope.scene_id} · revision {delivery.revision}</p>
    {delivery.draft.messages.map((message, index) => <div className="message" key={index}><h4>Message {index + 1}</h4>{message.segments.map((segment, part) => <p className="literal" key={part}>{segment.type === 'text' ? segment.text : `[${segment.type}] ${segment.text}${segment.target_id ? ` · ${segment.target_id}` : ''}${segment.media_ref ? ` · media reference ${segment.media_ref}` : ''}`}</p>)}</div>)}
    <div className="table-scroll"><table><caption>Transport receipts</caption><thead><tr><th scope="col">Message</th><th scope="col">State</th><th scope="col">Attempt</th><th scope="col">Recorded at</th><th scope="col">Transport ID</th></tr></thead><tbody>{delivery.message_receipts.map((receipt, index) => <tr key={`${receipt.attempt_id}:${index}`}><td>{receipt.message_index + 1}</td><td><span className={`badge ${receipt.state}`}>{receipt.state}</span></td><td>{receipt.attempt_id}</td><td>{receipt.at}</td><td>{receipt.transport_message_id ?? 'Not recorded'}</td></tr>)}</tbody></table></div>
  </article>)}</section>;
}

type Tab = 'Scenes' | 'Memory' | 'Deliveries' | 'Jobs' | 'Workers' | 'Budgets' | 'Evolution' | 'Experiments';
export default function App({ client }: { client?: ApiClient }) {
  const [controller] = useState(() => new ControlController(client ?? new ApiClient()));
  const view = useSyncExternalStore(controller.subscribe, controller.getSnapshot);
  const [token, setToken] = useState(''), [tab, setTab] = useState<Tab>('Scenes');
  useEffect(() => { void controller.start(); return () => controller.stop(); }, [controller]);
  const state = view.state;
  const tabs: Tab[] = ['Scenes', 'Memory', 'Deliveries', 'Jobs', 'Workers', ...(view.session?.role === 'admin' ? ['Budgets', 'Evolution', 'Experiments'] as Tab[] : [])];
  const connected = view.phase === 'live';
  return <><a className="skip" href="#main">Skip to content</a><header className="app-header"><div><p className="eyebrow">QQ COGNITION</p><h1>Control plane</h1><p className="muted">Current state, supporting evidence and deliberate operator actions.</p></div><div className="connection"><span className={`connection-dot ${view.phase}`} aria-hidden="true" /><span role="status">{view.phase === 'signedOut' ? 'Session required' : view.phase}</span>{view.session && <><span className="principal">{view.session.principal_id} · {view.session.role}</span><button type="button" onClick={() => void controller.disconnect()}>Sign out</button></>}</div></header>
    <main id="main" key={state?.contentCacheKey ?? ''}><ErrorNotice error={view.error} />{!view.session ? <section className="login card" aria-labelledby="connect-heading"><p className="eyebrow">AUTHORIZED ACCESS</p><h2 id="connect-heading">Connect to this instance</h2><p>Use an operator token configured by the instance administrator. Credentials are never stored in browser storage or placed in URLs.</p><form onSubmit={event => { event.preventDefault(); const supplied = token; setToken(''); void controller.connect(supplied); }}><label htmlFor="bearer-token">Bearer token</label><input id="bearer-token" type="password" value={token} autoComplete="off" spellCheck={false} required onChange={event => setToken(event.target.value)} /><button type="submit" disabled={view.phase === 'loading' || token.length === 0}>Connect</button></form><p className="muted">The session uses a same-origin HttpOnly cookie. CSRF protection stays in memory.</p></section> : <>
      <div className="toolbar"><nav aria-label="Control views">{tabs.map(item => <button type="button" key={item} aria-current={tab === item ? 'page' : undefined} onClick={() => setTab(item)}>{item}</button>)}</nav><button type="button" disabled={view.phase === 'loading'} onClick={() => void controller.reload()}>Refresh state</button></div>
      {!connected && <div role="status" className="notice">{view.phase === 'unavailable' ? 'Authority is unavailable. Commands are disabled until an authorized snapshot is loaded.' : 'Refreshing or reconnecting. Commands are disabled while current authority is unconfirmed.'}</div>}
      {!state && <p role="status">Loading authorized state…</p>}
      {state && <><section className="overview" aria-label="Current authority summary"><div><strong>{state.snapshot.scenes.length}</strong><span>loaded scenes</span></div><div><strong>{state.snapshot.jobs.filter(job => ['queued', 'running'].includes(job.state)).length}</strong><span>loaded active jobs</span></div><div><strong>{state.snapshot.deliveries.filter(delivery => ['unknown', 'partial'].includes(delivery.state)).length}</strong><span>loaded uncertain / partial</span></div><div><strong>{state.snapshot.workers.filter(worker => worker.state === 'ready').length}</strong><span>loaded ready workers</span></div></section><p className="snapshot-note">Authorized snapshot {state.snapshot.generated_at}. Overview collections are bounded; use list views to load older records.</p>
        {tab === 'Scenes' && <ScenePanel api={controller.api} state={state} disabled={!connected} onRefresh={() => controller.reload()} />}
        {tab === 'Memory' && <MemoryPanel api={controller.api} state={state} disabled={!connected} onRefresh={() => controller.reload()} />}
        {tab === 'Deliveries' && <><h2>Delivery outcomes</h2><ReceiptList deliveries={state.snapshot.deliveries} /><details><summary>Browse delivery history</summary><PageRecords<DeliveryIntent> api={controller.api} path="/deliveries" label="Delivery history" renderItem={item => <ReceiptList deliveries={[item]} />} /></details></>}
        {(['Jobs', 'Workers', 'Budgets'] as Tab[]).includes(tab) && <OperationsPanel key={tab} api={controller.api} state={state} disabled={!connected} onRefresh={() => controller.reload()} mode={tab === 'Jobs' ? 'jobs' : tab === 'Workers' ? 'workers' : 'budgets'} />}
        {(['Evolution', 'Experiments'] as Tab[]).includes(tab) && view.session.role === 'admin' && <EvolutionPanel key={tab} api={controller.api} state={state} disabled={!connected} onRefresh={() => controller.reload()} mode={tab === 'Evolution' ? 'evolution' : 'experiments'} />}
      </>}
    </>}</main><footer>Evidence summaries only. No hidden reasoning, quality claims or automatic resends.</footer></>;
}
