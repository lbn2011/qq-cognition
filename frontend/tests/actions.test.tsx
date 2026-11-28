import { afterEach, describe, expect, it } from 'vitest';
import { cleanup, render, screen, waitFor } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { ApiClient } from '../src/api/client';
import { fromSnapshot } from '../src/api/projection';
import { ScenePanel } from '../src/components/ScenePanel';
import { MemoryPanel } from '../src/components/MemoryPanel';
import { failure, memory, now, response, scope, session, snapshot } from './fixtures';
afterEach(cleanup);

describe('operator actions and private memory inspection', () => {
  it('pauses proactive work with the policy revision rather than the scene revision', async () => {
    const requests: RequestInit[] = [];
    const api = new ApiClient(async (_path, init) => { if (init?.method === 'PATCH') requests.push(init); return response(snapshot.scenes[0]); }); api.session = session;
    render(<ScenePanel api={api} state={fromSnapshot(snapshot, session)} onRefresh={() => {}} />);
    expect(screen.queryByRole('button', { name: 'Pause proactive work' })).not.toBeNull();
    await userEvent.click(screen.getByRole('button', { name: 'Pause proactive work' }));
    await waitFor(() => expect(requests).toHaveLength(1));
    expect(new Headers(requests[0]?.headers).get('If-Match')).toBe('"9"');
    expect(JSON.parse(String(requests[0]?.body))).toEqual({ proactive_paused: true });
  });

  it('does not expose an enabled operator action to a viewer', () => {
    const viewer = { ...session, role: 'viewer' as const };
    const api = new ApiClient(async () => response({})); api.session = viewer;
    render(<ScenePanel api={api} state={fromSnapshot(snapshot, viewer)} onRefresh={() => {}} />);
    expect(screen.queryByRole('button', { name: 'Pause proactive work' })).toBeNull();
  });

  it('renders an authorized deleted memory as a tombstone without correction controls', async () => {
    const api = new ApiClient(async () => response({ memory_id: memory.memory_id, revision: '5', scope, status: 'deleted', deleted_at: now })); api.session = session;
    render(<MemoryPanel api={api} state={fromSnapshot(snapshot, session)} onRefresh={() => {}} />);
    expect(screen.queryByLabelText('Memory ID')).not.toBeNull();
    await userEvent.type(screen.getByLabelText('Memory ID'), memory.memory_id); await userEvent.click(screen.getByRole('button', { name: 'Inspect memory' }));
    expect(await screen.findByText('deleted')).not.toBeNull(); expect(screen.queryByRole('button', { name: 'Correct memory' })).toBeNull();
  });

  it('clears the previous private record when a subsequent inspection returns 404', async () => {
    const api = new ApiClient(async path => String(path).includes('private-secret') ? failure(404, 'NOT_FOUND') : response(memory)); api.session = session;
    render(<MemoryPanel api={api} state={fromSnapshot(snapshot, session)} onRefresh={() => {}} />);
    expect(screen.queryByLabelText('Memory ID')).not.toBeNull();
    const input = screen.getByLabelText('Memory ID');
    await userEvent.type(input, memory.memory_id); await userEvent.click(screen.getByRole('button', { name: 'Inspect memory' }));
    expect(await screen.findByText(memory.claim)).not.toBeNull();
    await userEvent.clear(input); await userEvent.type(input, 'private-secret'); await userEvent.click(screen.getByRole('button', { name: 'Inspect memory' }));
    await waitFor(() => expect(screen.queryByText(memory.claim)).toBeNull()); expect(await screen.findByRole('alert')).not.toBeNull();
  });
});
