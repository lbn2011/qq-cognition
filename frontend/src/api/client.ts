import type { SessionView } from '../../../contracts/v1/types';

export class ApiFailure extends Error {
  status: number;
  code: string;
  currentRevision?: string;
  constructor(status: number, code: string, message: string, currentRevision?: string) { super(message); this.status = status; this.code = code; this.currentRevision = currentRevision; }
}

// Compilable behavioral RED baseline. Transport behavior is intentionally absent.
export class ApiClient {
  session: SessionView | null = null;
  readonly fetcher: typeof fetch;
  readonly onUnauthorized: () => void;
  constructor(fetcher: typeof fetch = globalThis.fetch.bind(globalThis), onUnauthorized: () => void = () => {}) { this.fetcher = fetcher; this.onUnauthorized = onUnauthorized; }
  async request<T>(_path: string, _init: RequestInit = {}): Promise<T> { return undefined as T; }
  async login(_token: string): Promise<SessionView> { return undefined as unknown as SessionView; }
  async restore(): Promise<SessionView> { return undefined as unknown as SessionView; }
  async logout(): Promise<void> {}
  async command<T>(_path: string, _method: string, _body: unknown, _revision?: string): Promise<T> { return undefined as T; }
}
