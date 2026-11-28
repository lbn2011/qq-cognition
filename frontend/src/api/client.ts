import type { SessionView } from '../../../contracts/v1/types';

export class ApiFailure extends Error {
  constructor(public status: number, public code: string, message: string, public currentRevision?: string) { super(message); }
}

// Compilable behavioral RED baseline. Transport behavior is intentionally absent.
export class ApiClient {
  session: SessionView | null = null;
  constructor(readonly fetcher: typeof fetch = globalThis.fetch.bind(globalThis), readonly onUnauthorized: () => void = () => {}) {}
  async request<T>(_path: string, _init: RequestInit = {}): Promise<T> { return undefined as T; }
  async login(_token: string): Promise<SessionView> { return undefined as unknown as SessionView; }
  async restore(): Promise<SessionView> { return undefined as unknown as SessionView; }
  async logout(): Promise<void> {}
  async command<T>(_path: string, _method: string, _body: unknown, _revision?: string): Promise<T> { return undefined as T; }
}
