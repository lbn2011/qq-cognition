import { useLayoutEffect } from 'react';
import { afterEach, describe, expect, it } from 'vitest';
import { cleanup, fireEvent, render, screen, waitFor } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { ApiClient } from '../src/api/client';
import { JsonCommand, PageRecords } from '../src/components/shared';
import { response, session } from './fixtures';
afterEach(cleanup);
describe('scope changes and deliberate command boundaries', () => {
  it('drops old-scope paginated rows before the new scope is painted', async () => {
    const api = new ApiClient(async (path, init) => {
      if (String(path).includes('/scene-b')) return new Promise<Response>((_resolve, reject) => init?.signal?.addEventListener('abort', () => reject(new DOMException('Aborted', 'AbortError'))));
      return response(String(path).includes('cursor=') ? { items: ['older-private-page'] } : { items: ['first-private-page'], next_cursor: 'opaque/+?=next' });
    }); api.session = session;
    const paints: string[] = [];
    function Observed({ path }: { path: string }) { useLayoutEffect(() => { paints.push(document.body.textContent ?? ''); }, [path]); return <PageRecords<string> api={api} path={path} label="Scope history" />; }
    const view = render(<Observed path="/scene-a" />);
    await screen.findByText(/first-private-page/);
    await userEvent.click(screen.getByRole('button', { name: 'Load more scope history' }));
    await screen.findByText(/older-private-page/);
    view.rerender(<Observed path="/scene-b" />);
    expect(paints.at(-1)).not.toContain('private-page');
    expect(screen.queryByText(/private-page/)).toBeNull();
  });

  it('keeps an edited JSON draft on its loaded precondition when a live revision advances', async () => {
    const sent: RequestInit[] = [];
    const api = new ApiClient(async (_path, init) => { sent.push(init ?? {}); return response({ revision: '12' }); }); api.session = session;
    const props = { api, onRefresh: () => {}, title: 'Change limit', path: '/budgets', method: 'PATCH', initial: { model_concurrency: 2 }, allowed: ['model_concurrency'] };
    const view = render(<JsonCommand {...props} revision="10" />);
    await userEvent.click(screen.getByText('Change limit', { selector: 'summary' }));
    fireEvent.change(screen.getByLabelText('Change limit JSON'), { target: { value: '{"model_concurrency":3}' } });
    view.rerender(<JsonCommand {...props} revision="11" initial={{ model_concurrency: 4 }} />);
    await userEvent.click(screen.getByRole('button', { name: 'Change limit' }));
    await waitFor(() => expect(sent).toHaveLength(1));
    expect(new Headers(sent[0]?.headers).get('If-Match')).toBe('"10"');
    expect(JSON.parse(String(sent[0]?.body))).toEqual({ model_concurrency: 3 });
  });

  it('retries only the captured payload, revision and command key after an uncertain result', async () => {
    const sent: RequestInit[] = [];
    const api = new ApiClient(async (_path, init) => { sent.push(init ?? {}); if (sent.length === 1) throw new TypeError('lost response'); return response({ revision: '12' }); }); api.session = session;
    const props = { api, onRefresh: () => {}, title: 'Change limit', path: '/budgets', method: 'PATCH', initial: { model_concurrency: 2 }, allowed: ['model_concurrency'] };
    render(<JsonCommand {...props} revision="10" />);
    await userEvent.click(screen.getByText('Change limit', { selector: 'summary' }));
    await userEvent.click(screen.getByRole('button', { name: 'Change limit' }));
    const retry = await screen.findByRole('button', { name: 'Retry same command' });
    fireEvent.change(screen.getByLabelText('Change limit JSON'), { target: { value: '{"model_concurrency":8}' } });
    expect(sent).toHaveLength(1);
    await userEvent.click(retry);
    await waitFor(() => expect(sent).toHaveLength(2));
    expect(sent[1]?.body).toBe(sent[0]?.body);
    expect(new Headers(sent[1]?.headers).get('If-Match')).toBe('"10"');
    expect(new Headers(sent[1]?.headers).get('Idempotency-Key')).toBe(new Headers(sent[0]?.headers).get('Idempotency-Key'));
  });
});
