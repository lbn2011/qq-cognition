import type { ControlSnapshot, SessionView } from '../../../contracts/v1/types';
import { ApiClient, ApiFailure } from './client';
import { applyProjection, fromSnapshot, type ControlState } from './projection';
import { decodeSse } from './stream';
export interface ControlView { phase: 'signedOut' | 'loading' | 'live' | 'reconnecting' | 'unavailable'; state: ControlState | null; session: SessionView | null; error?: ApiFailure; }

export class ControlController {
  readonly api: ApiClient;
  view: ControlView = { phase: 'signedOut', state: null, session: null };
  private listeners = new Set<() => void>();
  private operation = 0;
  private stopped = false;
  private retryCount = 0;
  private timer?: ReturnType<typeof setTimeout>;
  private watchdog?: ReturnType<typeof setTimeout>;
  private stream?: AbortController;
  private startup?: AbortController;
  private unsubscribe?: () => void;
  constructor(api: ApiClient) { this.api = api; this.attachInvalidation(); }
  subscribe = (listener: () => void): (() => void) => { this.listeners.add(listener); return () => { this.listeners.delete(listener); }; };
  getSnapshot = (): ControlView => this.view;
  private publish(view: ControlView): void { this.view = view; this.listeners.forEach(listener => listener()); }
  private attachInvalidation(): void {
    if (!this.unsubscribe) this.unsubscribe = this.api.subscribeInvalidation(() => { this.operation++; this.cancelConnection(); this.publish({ phase: 'signedOut', state: null, session: null }); });
  }
  private cancelConnection(): void { clearTimeout(this.timer); clearTimeout(this.watchdog); this.stream?.abort(); this.stream = undefined; this.startup?.abort(); this.startup = undefined; }
  private active(operation: number): boolean { return !this.stopped && operation === this.operation; }
  private async bootstrap(token?: string): Promise<void> {
    this.stopped = false; this.attachInvalidation(); const operation = ++this.operation; this.cancelConnection();
    const startup = new AbortController(); this.startup = startup;
    this.publish({ phase: 'loading', state: null, session: this.api.session });
    try {
      const session = token === undefined ? await this.api.restore(startup.signal) : await this.api.login(token, startup.signal);
      if (!this.active(operation)) return;
      this.publish({ phase: 'loading', state: null, session });
      const snapshot = await this.api.request<ControlSnapshot>('/snapshot', { signal: startup.signal });
      if (!this.active(operation)) return;
      const state = fromSnapshot(snapshot, session);
      this.publish({ phase: 'reconnecting', state, session });
      void this.consume(operation);
    } catch (cause) {
      if (!this.active(operation)) return;
      const error = cause instanceof ApiFailure ? cause : new ApiFailure(0, 'INVALID_SNAPSHOT', 'The authorized snapshot could not be loaded.');
      this.publish({ phase: error.status === 401 ? 'signedOut' : 'unavailable', state: null, session: error.status === 401 ? null : this.api.session, error });
    } finally { if (this.startup === startup) this.startup = undefined; }
  }
  async start(): Promise<void> { this.retryCount = 0; await this.bootstrap(); }
  async connect(token: string): Promise<void> { this.api.clearSession(); this.retryCount = 0; await this.bootstrap(token); }
  async reload(): Promise<void> { this.retryCount = 0; await this.bootstrap(); }
  async disconnect(): Promise<void> {
    this.operation++; this.cancelConnection(); this.publish({ phase: 'signedOut', state: null, session: null });
    try { await this.api.logout(); } catch { this.publish({ phase: 'signedOut', state: null, session: null, error: new ApiFailure(0, 'LOGOUT_UNCONFIRMED', 'Local credentials were cleared. Server logout could not be confirmed; retry sign-out before leaving this browser.') }); }
  }
  stop(): void { this.stopped = true; this.operation++; this.cancelConnection(); this.unsubscribe?.(); this.unsubscribe = undefined; }

  private async consume(operation: number): Promise<void> {
    const state = this.view.state;
    if (!this.active(operation) || !state || !this.api.session) return;
    const abort = new AbortController(); this.stream = abort;
    const started = Date.now();
    const arm = (milliseconds: number) => { clearTimeout(this.watchdog); this.watchdog = setTimeout(() => abort.abort(), milliseconds); };
    arm(20000);
    try {
      const response = await this.api.openEvents(state.snapshot.cursor, abort.signal);
      if (!this.active(operation)) return;
      this.publish({ ...this.view, phase: 'live', error: undefined }); arm(45000);
      const reader = response.body!.getReader();
      const chunks = async function* (): AsyncGenerator<Uint8Array> { try { while (!abort.signal.aborted) { const result = await reader.read(); if (result.done) return; arm(45000); yield result.value; } } finally { await reader.cancel().catch(() => {}); reader.releaseLock(); } };
      for await (const item of decodeSse(chunks())) {
        if (!this.active(operation) || !this.view.state) return;
        const projected = applyProjection(this.view.state, item.event);
        this.publish({ ...this.view, phase: 'live', state: { ...projected, snapshot: { ...projected.snapshot, cursor: item.cursor } }, error: undefined });
        this.retryCount = 0;
      }
      throw new ApiFailure(0, 'STREAM_DISCONNECTED', 'The event connection ended. Reconnecting from the last accepted cursor.', undefined, true);
    } catch (cause) {
      if (!this.active(operation)) return;
      const error = cause instanceof ApiFailure ? cause : new ApiFailure(0, 'STREAM_DISCONNECTED', 'The event connection was interrupted.', undefined, true);
      if (error.status === 401) { this.api.clearSession(); return; }
      if (Date.now() - started >= 30000) this.retryCount = 0;
      this.retryCount++;
      if (this.retryCount > 8) { this.publish({ phase: 'unavailable', state: null, session: this.api.session, error: new ApiFailure(0, 'RECONNECT_LIMIT', 'Automatic recovery is paused. Refresh state to retry explicitly.') }); return; }
      const resnapshot = ['RESYNC_REQUIRED', 'PROJECTION_REFRESH', 'INVALID_EVENT_STREAM', 'INVALID_PROJECTION', 'INVALID_REVISION', 'INVALID_RESPONSE'].includes(error.code);
      this.publish({ ...this.view, phase: 'reconnecting', state: resnapshot ? null : this.view.state, error });
      const delay = resnapshot && this.retryCount === 1 ? 0 : Math.min(15000, 500 * 2 ** (this.retryCount - 1));
      this.timer = setTimeout(() => { if (this.active(operation)) { if (resnapshot) void this.bootstrap(); else void this.consume(operation); } }, delay);
    } finally { if (this.stream === abort) { clearTimeout(this.watchdog); this.stream = undefined; } abort.abort(); }
  }
}
