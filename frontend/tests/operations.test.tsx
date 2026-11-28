import { afterEach, describe, expect, it } from 'vitest';
import { cleanup, fireEvent, render, screen, waitFor } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import type { BudgetConfiguration, Job } from '../../contracts/v1/types';
import { ApiClient } from '../src/api/client';
import { fromSnapshot } from '../src/api/projection';
import { OperationsPanel } from '../src/components/OperationsPanel';
import { EvolutionPanel } from '../src/components/EvolutionPanel';
import { budget, now, response, scene, scope, session, snapshot } from './fixtures';
afterEach(cleanup);
const job: Job = { job_id: 'job:fixture', revision: '17', spec: { kind: 'research', scope, scene_epoch: scene.epoch, identity_revision: '3', policy_revision: scene.policy.revision, budget, deadline_at: now, question: 'Find permitted evidence', evidence_refs: [], artifact_refs: [] }, state: 'running', cancellation_requested: false, created_at: now, updated_at: now };
const budgets: BudgetConfiguration = { revision: '12', model_concurrency: 2, foreground_reserve: 1, foreground_queue: 16, background_queue: 8, per_scene_queue: 4, foreground: budget, deep: budget, background: budget };
describe('queue, budget and evolution command contracts', () => {
  it('submits only the documented job input and never supplies owner-assigned epochs', async () => {
    const requests: { path: string; init: RequestInit }[] = [];
    const api = new ApiClient(async (path, init) => { if (init?.method === 'POST') requests.push({ path: String(path), init }); return response(init?.method === 'POST' ? job : { items: [] }); }); api.session = session;
    render(<OperationsPanel mode="jobs" api={api} state={fromSnapshot(snapshot, session)} onRefresh={() => {}} />);
    expect(screen.queryByLabelText('Job question')).not.toBeNull();
    await userEvent.type(screen.getByLabelText('Job question'), 'Find permitted evidence');
    await userEvent.selectOptions(screen.getByLabelText('Job kind'), 'research');
    await userEvent.click(screen.getByRole('button', { name: 'Submit job' }));
    await waitFor(() => expect(requests).toHaveLength(1));
    expect(requests[0]?.path).toBe('/api/v1/jobs');
    const body = JSON.parse(String(requests[0]?.init.body));
    expect(Object.keys(body).sort()).toEqual(['budget', 'deadline_at', 'kind', 'question', 'scene_id']);
    expect(body).toMatchObject({ scene_id: scope.scene_id, kind: 'research', question: 'Find permitted evidence', budget });
    expect(Number.isFinite(Date.parse(body.deadline_at))).toBe(true);
  });

  it('cancels a running job using the job revision and no automatic delivery action', async () => {
    const requests: { path: string; init: RequestInit }[] = [];
    const api = new ApiClient(async (path, init) => { if (init?.method === 'POST') requests.push({ path: String(path), init }); return response(init?.method === 'POST' ? job : { items: [job] }); }); api.session = session;
    render(<OperationsPanel mode="jobs" api={api} state={fromSnapshot({ ...snapshot, jobs: [job] }, session)} onRefresh={() => {}} />);
    expect(screen.queryByRole('button', { name: `Cancel ${job.job_id}` })).not.toBeNull();
    await userEvent.click(screen.getByRole('button', { name: `Cancel ${job.job_id}` }));
    await waitFor(() => expect(requests).toHaveLength(1));
    expect(requests[0]?.path).toBe('/api/v1/jobs/job%3Afixture/cancel');
    expect(new Headers(requests[0]?.init.headers).get('If-Match')).toBe('"17"');
    expect(JSON.parse(String(requests[0]?.init.body))).toEqual({});
    expect(requests.some(request => request.path.includes('deliveries'))).toBe(false);
  });

  it('uses the authoritative budget revision for an administrator patch', async () => {
    const admin = { ...session, role: 'admin' as const }, patches: RequestInit[] = [];
    const api = new ApiClient(async (_path, init) => { if (init?.method === 'PATCH') patches.push(init); return response(budgets); }); api.session = admin;
    render(<OperationsPanel mode="budgets" api={api} state={fromSnapshot({ ...snapshot, budgets }, admin)} onRefresh={() => {}} />);
    expect(await screen.findByText('Update global budgets', { selector: 'summary' })).not.toBeNull();
    await userEvent.click(screen.getByText('Update global budgets', { selector: 'summary' }));
    fireEvent.change(screen.getByLabelText('Update global budgets JSON'), { target: { value: '{"model_concurrency":3}' } });
    await userEvent.click(screen.getByRole('button', { name: 'Update global budgets' }));
    await waitFor(() => expect(patches).toHaveLength(1));
    expect(new Headers(patches[0]?.headers).get('If-Match')).toBe('"12"');
    expect(JSON.parse(String(patches[0]?.body))).toEqual({ model_concurrency: 3 });
  });

  it('rejects server-owned activation metadata before submitting an evolution proposal', async () => {
    const admin = { ...session, role: 'admin' as const }, posts: RequestInit[] = [];
    const api = new ApiClient(async (_path, init) => { if (init?.method === 'POST') posts.push(init); return response({ items: [] }); }); api.session = admin;
    render(<EvolutionPanel mode="evolution" api={api} state={fromSnapshot({ ...snapshot, evolution: [], experiments: [] }, admin)} onRefresh={() => {}} />);
    expect(screen.queryByText('Propose evolution candidate', { selector: 'summary' })).not.toBeNull();
    await userEvent.click(screen.getByText('Propose evolution candidate', { selector: 'summary' }));
    fireEvent.change(screen.getByLabelText('Propose evolution candidate JSON'), { target: { value: '{"activation":{"expires_at":"2026-12-01T00:00:00Z"}}' } });
    await userEvent.click(screen.getByRole('button', { name: 'Propose evolution candidate' }));
    expect(await screen.findByRole('alert')).not.toBeNull(); expect(posts).toHaveLength(0);
  });
});
