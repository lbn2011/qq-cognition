import type { ResponseEnvelope, SessionView } from '../../../contracts/v1/types';

export class ApiFailure extends Error {
  status: number;
  code: string;
  currentRevision?: string;
  retryable: boolean;
  constructor(status: number, code: string, message: string, currentRevision?: string, retryable = false) {
    super(message); this.name = 'ApiFailure'; this.status = status; this.code = code;
    this.currentRevision = currentRevision; this.retryable = retryable;
  }
}
interface PendingCommand { key: string; requestId: string; inFlight?: Promise<unknown>; }
export const isRecord = (value: unknown): value is Record<string, unknown> => typeof value === 'object' && value !== null && !Array.isArray(value);
export function revisionValue(value: string): bigint {
  if (!/^(0|[1-9][0-9]{0,19})$/.test(value) || BigInt(value) > 18446744073709551615n) throw new ApiFailure(0, 'INVALID_REVISION', 'The server returned an invalid revision. Refresh is required.');
  return BigInt(value);
}

export class ApiClient {
  session: SessionView | null = null;
  readonly fetcher: typeof fetch;
  readonly onUnauthorized: () => void;
  private pending = new Map<string, PendingCommand>();
  private generation = 0;
  private invalidations = new Set<() => void>();
  subscribeInvalidation(listener: () => void): () => void { this.invalidations.add(listener); return () => { this.invalidations.delete(listener); }; }
  constructor(fetcher: typeof fetch = globalThis.fetch.bind(globalThis), onUnauthorized: () => void = () => {}) { this.fetcher = fetcher; this.onUnauthorized = onUnauthorized; }

  url(path: string): string {
    if (!path.startsWith('/') || path.startsWith('//') || /[\\\u0000-\u001f]/.test(path)) throw new ApiFailure(0, 'INVALID_TARGET', 'Only the same-origin control API is allowed.');
    const target = path.startsWith('/api/v1/') ? path : `/api/v1${path}`;
    const url = new URL(target, location.origin);
    if (url.origin !== location.origin || !url.pathname.startsWith('/api/v1/') || url.username || url.password || url.hash) throw new ApiFailure(0, 'INVALID_TARGET', 'Only the same-origin control API is allowed.');
    return `${url.pathname}${url.search}`;
  }

  clearSession(): void { this.generation++; this.session = null; this.pending.clear(); this.onUnauthorized(); this.invalidations.forEach(listener => listener()); }

  async request<T>(path: string, init: RequestInit = {}): Promise<T> {
    const target = this.url(path), generation = this.generation;
    const headers = new Headers(init.headers);
    headers.set('Accept', 'application/json');
    if (init.body !== undefined && init.body !== null) headers.set('Content-Type', 'application/json');
    const controller = new AbortController();
    const abort = () => controller.abort();
    init.signal?.addEventListener('abort', abort, { once: true });
    if (init.signal?.aborted) controller.abort();
    const timeout = setTimeout(abort, 20000);
    const ensureCurrent = () => {
      if (controller.signal.aborted || init.signal?.aborted) throw new ApiFailure(0, 'NETWORK_UNCERTAIN', 'The request was cancelled; any response was discarded. Preserve the same command identity if its result is uncertain.', undefined, true);
      if (generation !== this.generation) throw new ApiFailure(401, 'AUTHORIZATION_CHANGED', 'Authorization changed; the previous response was discarded.');
    };
    try {
      let response: Response;
      try { response = await this.fetcher(target, { ...init, headers, credentials: 'same-origin', cache: 'no-store', redirect: 'error', signal: controller.signal }); }
      catch { throw new ApiFailure(0, 'NETWORK_UNCERTAIN', 'The request result is uncertain. Retry this same command to preserve its identity.', undefined, true); }
      ensureCurrent();
      if (response.status === 401) { this.clearSession(); throw new ApiFailure(401, 'SESSION_REQUIRED', 'The authorized session ended. Connect again.'); }
      let payload: unknown;
      if (response.headers.get('Content-Type')?.includes('application/json')) {
        try { payload = await response.json(); } catch { /* Never display an upstream body. */ }
      }
      ensureCurrent();
      if (!response.ok) {
        const error = isRecord(payload) && isRecord(payload.error) ? payload.error : undefined;
        throw new ApiFailure(response.status, typeof error?.code === 'string' ? error.code : `HTTP_${response.status}`, typeof error?.message === 'string' ? error.message : 'The control service is unavailable or returned an invalid response.', typeof error?.current_revision === 'string' ? error.current_revision : undefined, error?.retryable === true || response.status >= 500);
      }
      if (!isRecord(payload) || typeof payload.request_id !== 'string' || !('data' in payload)) throw new ApiFailure(0, 'INVALID_RESPONSE', 'The control service returned an invalid response. Refresh is required.');
      return (payload as unknown as ResponseEnvelope<T>).data;
    } finally { clearTimeout(timeout); init.signal?.removeEventListener('abort', abort); }
  }

  private installSession(value: SessionView): SessionView {
    if (!value || typeof value.principal_id !== 'string' || !['viewer', 'operator', 'admin'].includes(value.role) || !Array.isArray(value.allowed_scenes) || !value.allowed_scenes.every(item => typeof item === 'string') || typeof value.csrf_token !== 'string') throw new ApiFailure(0, 'INVALID_SESSION', 'The server returned an invalid session.');
    revisionValue(value.policy_revision);
    if (this.session?.principal_id !== value.principal_id || this.session?.policy_revision !== value.policy_revision || this.session?.role !== value.role || JSON.stringify(this.session?.allowed_scenes) !== JSON.stringify(value.allowed_scenes)) { this.pending.clear(); this.generation++; }
    this.session = value; return value;
  }

  async login(token: string, signal?: AbortSignal): Promise<SessionView> {
    return this.installSession(await this.request<SessionView>('/session', { method: 'POST', headers: { Authorization: `Bearer ${token}`, Origin: location.origin, 'X-Request-ID': crypto.randomUUID() }, body: '{}', signal }));
  }
  async restore(signal?: AbortSignal): Promise<SessionView> { return this.installSession(await this.request<SessionView>('/session', { signal })); }
  async logout(): Promise<void> {
    const headers = { Origin: location.origin, 'X-CSRF-Token': this.session?.csrf_token ?? '', 'X-Request-ID': crypto.randomUUID() };
    this.clearSession();
    await this.request('/session', { method: 'DELETE', headers });
  }

  async openEvents(cursor: string, signal: AbortSignal): Promise<Response> {
    const generation = this.generation;
    let response: Response;
    try { response = await this.fetcher(this.url(`/events?after=${encodeURIComponent(cursor)}`), { headers: { Accept: 'text/event-stream' }, credentials: 'same-origin', cache: 'no-store', redirect: 'error', signal }); }
    catch { throw new ApiFailure(0, 'STREAM_DISCONNECTED', 'The event connection was interrupted.', undefined, true); }
    if (response.status === 401) { this.clearSession(); throw new ApiFailure(401, 'SESSION_REQUIRED', 'The authorized session ended. Connect again.'); }
    if (generation !== this.generation) throw new ApiFailure(401, 'AUTHORIZATION_CHANGED', 'Authorization changed; the previous stream was discarded.');
    if (!response.ok) {
      let payload: unknown; try { payload = await response.json(); } catch { /* Do not expose upstream HTML. */ }
      const error = isRecord(payload) && isRecord(payload.error) ? payload.error : undefined;
      throw new ApiFailure(response.status, typeof error?.code === 'string' ? error.code : `HTTP_${response.status}`, 'The event connection requires recovery.', undefined, response.status >= 500);
    }
    if (!response.headers.get('Content-Type')?.includes('text/event-stream') || !response.body) throw new ApiFailure(0, 'INVALID_EVENT_STREAM', 'The service did not return an event stream.');
    return response;
  }

  async command<T>(path: string, method: string, body: unknown, revision?: string): Promise<T> {
    this.url(path);
    if (!this.session) throw new ApiFailure(401, 'SESSION_REQUIRED', 'Connect an authorized session before changing state.');
    if (revision !== undefined) revisionValue(revision);
    const encoded = body === undefined ? undefined : JSON.stringify(body);
    const identity = JSON.stringify([this.session.principal_id, this.session.policy_revision, method, path, encoded, revision]);
    let pending = this.pending.get(identity);
    if (!pending) {
      if (this.pending.size >= 64) throw new ApiFailure(0, 'UNCERTAIN_COMMAND_LIMIT', 'Resolve earlier uncertain commands before submitting more.');
      pending = { key: crypto.randomUUID(), requestId: crypto.randomUUID() }; this.pending.set(identity, pending);
    }
    if (pending.inFlight) return pending.inFlight as Promise<T>;
    const entry = pending;
    const headers: Record<string, string> = { Origin: location.origin, 'X-CSRF-Token': this.session.csrf_token, 'Idempotency-Key': entry.key, 'X-Request-ID': entry.requestId };
    if (revision !== undefined) headers['If-Match'] = `"${revision}"`;
    entry.inFlight = this.request<T>(path, { method, headers, ...(encoded === undefined ? {} : { body: encoded }) }).then(value => { this.pending.delete(identity); return value; }).catch((error: unknown) => {
      if (!(error instanceof ApiFailure) || (error.status !== 0 && !error.retryable && !['IDEMPOTENCY_RESULT_REDACTED', 'IDEMPOTENCY_EXPIRED'].includes(error.code))) this.pending.delete(identity);
      throw error;
    }).finally(() => { entry.inFlight = undefined; });
    return entry.inFlight as Promise<T>;
  }

  async search<T>(body: unknown, signal?: AbortSignal): Promise<T> {
    if (!this.session) throw new ApiFailure(401, 'SESSION_REQUIRED', 'Connect an authorized session first.');
    return this.request<T>('/memory/search', { method: 'POST', headers: { Origin: location.origin, 'X-CSRF-Token': this.session.csrf_token, 'X-Request-ID': crypto.randomUUID() }, body: JSON.stringify(body), signal });
  }
}
