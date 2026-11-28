import { afterEach, describe, expect, it } from 'vitest';
import { act, cleanup, render, screen, waitFor } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import App from '../src/App';
import { ApiClient } from '../src/api/client';
import { event, memory, now, response, scope, session, snapshot } from './fixtures';
afterEach(cleanup);
describe('open private detail invalidation', () => {
  it('removes cached lineage claims when any displayed source is tombstoned', async () => {
    let push: ((wire: string) => void) | undefined;
    const child = { ...memory, memory_id: 'memory:private-child', claim: 'Private child claim awaiting deletion' };
    const api = new ApiClient(async (path, init) => {
      const route = String(path);
      if (route.endsWith('/session')) return response(session);
      if (route.endsWith('/snapshot')) return response(snapshot);
      if (route.includes('/events?')) return new Response(new ReadableStream<Uint8Array>({ start(controller) { push = wire => controller.enqueue(new TextEncoder().encode(wire)); init?.signal?.addEventListener('abort', () => { try { controller.close(); } catch {} }, { once: true }); } }), { headers: { 'Content-Type': 'text/event-stream' } });
      if (route.endsWith('/lineage')) return response({ root: memory, nodes: [memory, child], edges: [{ from: memory.memory_id, to: child.memory_id, relation: 'source' }], truncated: false });
      if (route.includes('/memories/')) return response(memory);
      return response({ items: [] });
    });
    render(<App client={api} />);
    await userEvent.click(await screen.findByRole('button', { name: 'Memory', exact: true }));
    await userEvent.type(screen.getByLabelText('Memory ID'), memory.memory_id);
    await userEvent.click(screen.getByRole('button', { name: 'Inspect memory', exact: true }));
    await screen.findByText(memory.claim);
    await userEvent.click(screen.getByRole('button', { name: 'Inspect lineage' }));
    await screen.findByText(/Private child claim awaiting deletion/);
    await waitFor(() => expect(push).toBeTypeOf('function'));
    const deleted = { ...event('memory', child.memory_id, '5', { memory_id: child.memory_id, revision: '5', scope, status: 'deleted', deleted_at: now }), kind: 'memory.deleted' };
    act(() => push?.(`event: memory.deleted\nid: opaque-after-deletion\ndata: ${JSON.stringify(deleted)}\n\n`));
    await waitFor(() => expect(screen.queryByText(/Private child claim awaiting deletion/)).toBeNull());
    expect(screen.queryByRole('button', { name: /resend/i })).toBeNull();
  });
});
