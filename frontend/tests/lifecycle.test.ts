import { afterEach, describe, expect, it } from 'vitest';
import { waitFor } from '@testing-library/react';
import { ApiClient } from '../src/api/client';
import { ControlController } from '../src/api/lifecycle';
import { event, failure, response, scene, scope, session, snapshot } from './fixtures';
const controllers: ControlController[] = [];
afterEach(() => controllers.splice(0).forEach(controller => controller.stop()));
function events(init?: RequestInit, wire = ''): Response {
  return new Response(new ReadableStream({ start(controller) { if (wire) controller.enqueue(new TextEncoder().encode(wire)); init?.signal?.addEventListener('abort', () => { try { controller.close(); } catch {} }, { once: true }); } }), { headers: { 'Content-Type': 'text/event-stream' } });
}
function control(fetcher: typeof fetch): ControlController { const controller = new ControlController(new ApiClient(fetcher)); controllers.push(controller); return controller; }

describe('authorized snapshot and resume lifecycle', () => {
  it('loads snapshot before subscribing and URL-encodes the opaque cursor unchanged', async () => {
    const paths: string[] = [];
    const controller = control(async (path, init) => { paths.push(String(path)); if (String(path).endsWith('/session')) return response(session); if (String(path).endsWith('/snapshot')) return response(snapshot); return events(init); });
    await controller.start();
    expect(controller.view.state?.snapshot.cursor).toBe(snapshot.cursor);
    expect(paths).toEqual(['/api/v1/session', '/api/v1/snapshot', '/api/v1/events?after=opaque%2F%2B%3F%3Dcursor']);
  });

  it('replaces projections with a fresh snapshot when the server rejects an expired cursor', async () => {
    let streams = 0, snapshots = 0;
    const controller = control(async (path, init) => {
      if (String(path).endsWith('/session')) return response(session);
      if (String(path).endsWith('/snapshot')) return response(++snapshots === 1 ? snapshot : { ...snapshot, cursor: 'fresh-cursor', scenes: [] });
      if (++streams === 1) return failure(409, 'RESYNC_REQUIRED'); return events(init);
    });
    await controller.start();
    await waitFor(() => expect(controller.view.state?.snapshot.cursor).toBe('fresh-cursor'));
    expect(controller.view.state?.snapshot.scenes).toEqual([]); expect(snapshots).toBe(2);
  });

  it('applies a raced update exactly once and advances only the opaque transport cursor', async () => {
    const newer = event('scene', scope.scene_id, '9007199254740994', { ...scene, revision: '9007199254740994', queued_jobs: 2 });
    const wire = `event: scene.updated\nid: c-one\ndata: ${JSON.stringify(newer)}\n\nevent: scene.updated\nid: c-two\ndata: ${JSON.stringify(newer)}\n\n`;
    const controller = control(async (path, init) => String(path).endsWith('/session') ? response(session) : String(path).endsWith('/snapshot') ? response(snapshot) : events(init, wire));
    await controller.start(); await waitFor(() => expect(controller.view.state?.snapshot.cursor).toBe('c-two'));
    expect(controller.view.state?.snapshot.scenes[0]?.queued_jobs).toBe(2); expect(controller.view.state?.seen).toHaveLength(1);
  });

  it('purges private projections immediately when the shared session is invalidated', async () => {
    const controller = control(async (path, init) => String(path).endsWith('/session') ? response(session) : String(path).endsWith('/snapshot') ? response(snapshot) : events(init));
    await controller.start(); expect(controller.view.state).not.toBeNull();
    controller.api.clearSession(); expect(controller.view.state).toBeNull(); expect(controller.view.session).toBeNull(); expect(controller.view.phase).toBe('signedOut');
  });

  it('does not let a stopped startup poison the replacement authorization generation', async () => {
    const restores: ((value: Response) => void)[] = [];
    const controller = control(async (path, init) => String(path).endsWith('/session') ? new Promise<Response>(resolve => restores.push(resolve)) : String(path).endsWith('/snapshot') ? response(snapshot) : events(init));
    const stoppedStart = controller.start(); controller.stop(); const currentStart = controller.start();
    expect(restores).toHaveLength(2);
    restores[0]?.(response(session)); await stoppedStart;
    restores[1]?.(response(session)); await currentStart;
    await waitFor(() => expect(controller.view.phase).toBe('live'));
    expect(controller.view.session?.principal_id).toBe(session.principal_id);
    expect(controller.view.state?.snapshot.cursor).toBe(snapshot.cursor);
  });

  it('shows authority failure as unavailable instead of an authoritative empty snapshot', async () => {
    const controller = control(async path => String(path).endsWith('/session') ? response(session) : failure(503, 'AUTHORITY_UNAVAILABLE'));
    await controller.start(); expect(controller.view.phase).toBe('unavailable'); expect(controller.view.state).toBeNull(); expect(controller.view.error?.code).toBe('AUTHORITY_UNAVAILABLE');
  });
});
