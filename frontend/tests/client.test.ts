import { describe, it, expect } from 'vitest';
import { ApiClient, ApiFailure } from '../src/api/client';
import { failure, response, session } from './fixtures';

describe('same-origin authority client', () => {
  // Missing headers or Number-coerced If-Match must break the emitted request assertion.
  it('uses cookie credentials, CSRF, exact policy revision and UUID command identities', async () => {
    const sent: { path: string; init?: RequestInit }[] = [];
    const fetcher: typeof fetch = async (path, init) => { sent.push({ path: String(path), init }); return response({ revision: '10' }); };
    const api = new ApiClient(fetcher); api.session = session;
    await api.command('/scenes/fixture:group/policy', 'PATCH', { proactive_paused: true }, '9007199254740993');
    expect(sent).toHaveLength(1);
    const headers = new Headers(sent[0]?.init?.headers);
    expect(headers.get('If-Match')).toBe('"9007199254740993"');
    expect(headers.get('X-CSRF-Token')).toBe('synthetic-csrf');
    expect(headers.get('Origin')).toBe(location.origin);
    expect(headers.get('Idempotency-Key')).toMatch(/^[0-9a-f-]{36}$/i);
    expect(headers.get('X-Request-ID')).toMatch(/^[0-9a-f-]{36}$/i);
    expect(sent[0]?.init?.credentials).toBe('same-origin');
    expect(sent[0]?.path).toBe('/api/v1/scenes/fixture:group/policy');
  });

  it('preserves command identity after a lost response instead of creating a second mutation', async () => {
    const keys: (string | null)[] = []; let attempts = 0;
    const fetcher: typeof fetch = async (_path, init) => { keys.push(new Headers(init?.headers).get('Idempotency-Key')); if (++attempts === 1) throw new TypeError('network'); return response({ ok: true }); };
    const api = new ApiClient(fetcher); api.session = session;
    await expect(api.command('/jobs', 'POST', { question: 'One request' })).rejects.toBeInstanceOf(ApiFailure);
    await api.command('/jobs', 'POST', { question: 'One request' });
    expect(keys).toHaveLength(2); expect(keys[0]).toBeTruthy(); expect(keys[1]).toBe(keys[0]);
  });

  it('returns a typed stale conflict with authorized current revision without retry', async () => {
    let calls = 0;
    const api = new ApiClient(async () => { calls++; return failure(409, 'REVISION_CONFLICT', 'Changed', '9007199254740994'); }); api.session = session;
    await expect(api.command('/jobs/j/cancel', 'POST', { reason: 'stop' }, '9007199254740993')).rejects.toMatchObject({ status: 409, code: 'REVISION_CONFLICT', currentRevision: '9007199254740994' });
    expect(calls).toBe(1);
  });

  it('clears in-memory session on 401 and never returns a private response', async () => {
    let revoked = false; const api = new ApiClient(async () => failure(401, 'SESSION_EXPIRED'), () => { revoked = true; }); api.session = session;
    await expect(api.request('/snapshot')).rejects.toMatchObject({ status: 401 });
    expect(api.session).toBeNull(); expect(revoked).toBe(true);
  });

  it('rejects cross-origin credential targets before transport', async () => {
    let calls = 0; const api = new ApiClient(async () => { calls++; return response(session); });
    await expect(api.request('https://untrusted.invalid/steal')).rejects.toBeInstanceOf(ApiFailure);
    expect(calls).toBe(0);
  });

  it('keeps login bearer out of URLs and browser storage', async () => {
    const requests: { path: string; auth: string | null }[] = [];
    const api = new ApiClient(async (path, init) => { requests.push({ path: String(path), auth: new Headers(init?.headers).get('Authorization') }); return response(session); });
    await api.login('synthetic-login-secret');
    expect(requests).toEqual([{ path: '/api/v1/session', auth: 'Bearer synthetic-login-secret' }]);
    expect(api.session?.principal_id).toBe('operator:test');
    expect(localStorage.length).toBe(0); expect(sessionStorage.length).toBe(0);
  });

  it('never returns a late private response after the session was cleared', async () => {
    let release!: (value: Response) => void;
    const api = new ApiClient(async () => new Promise<Response>(resolve => { release = resolve; })); api.session = session;
    const pending = api.request('/snapshot'); api.clearSession(); release(response({ private: 'must be discarded' }));
    await expect(pending).rejects.toBeInstanceOf(ApiFailure);
  });

  it.each(['IDEMPOTENCY_EXPIRED', 'IDEMPOTENCY_RESULT_REDACTED'])('retains the logical command identity after %s instead of silently replacing it', async code => {
    const keys: (string | null)[] = [];
    const api = new ApiClient(async (_path, init) => { keys.push(new Headers(init?.headers).get('Idempotency-Key')); return failure(409, code); }); api.session = session;
    await expect(api.command('/jobs', 'POST', { question: 'Uncertain original request' })).rejects.toMatchObject({ code });
    await expect(api.command('/jobs', 'POST', { question: 'Uncertain original request' })).rejects.toMatchObject({ code });
    expect(keys).toHaveLength(2); expect(keys[0]).toBeTruthy(); expect(keys[1]).toBe(keys[0]);
  });

  it('does not expose HTML from a non-API upstream error body', async () => {
    const api = new ApiClient(async () => new Response('<script>private provider payload</script>', { status: 503 }));
    try { await api.request('/snapshot'); expect.fail('must fail'); } catch (error) { expect(error).toBeInstanceOf(ApiFailure); expect(String(error)).not.toContain('private provider payload'); }
  });
});
