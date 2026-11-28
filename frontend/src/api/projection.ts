import type { BudgetConfiguration, ControlSnapshot, DeliveryIntent, EvolutionCandidate, ExperimentRecord, IdentityView, Job, MemoryView, ProjectionEvent, SceneState, SessionView, WorkerView } from '../../../contracts/v1/types';
import { ApiFailure, isRecord, revisionValue } from './client';

export interface ControlState { snapshot: ControlSnapshot; memories: Record<string, MemoryView>; seen: string[]; session: SessionView; revisions: Record<string, string>; contentCacheKey: string; }
export const canRead = (session: SessionView, sceneId: string): boolean => session.allowed_scenes.includes(sceneId);
const keyOf = (kind: string, id: string) => `${kind}:${id}`;
const invalid = () => new ApiFailure(0, 'INVALID_PROJECTION', 'The event stream needs a fresh authorized snapshot.');
function upsert<T>(rows: T[], value: T, id: (item: T) => string): T[] { return [value, ...rows.filter(item => id(item) !== id(value))].slice(0, 500); }
function scopeId(value: unknown): string | undefined { return isRecord(value) && typeof value.scene_id === 'string' ? value.scene_id : undefined; }

export function fromSnapshot(snapshot: ControlSnapshot, session: SessionView): ControlState {
  if (snapshot.schema_version !== '1' || typeof snapshot.cursor !== 'string' || !['scenes', 'jobs', 'deliveries', 'workers', 'identity'].every(key => Array.isArray((snapshot as unknown as Record<string, unknown>)[key]))) throw invalid();
  const filtered: ControlSnapshot = {
    ...snapshot,
    scenes: snapshot.scenes.filter(item => canRead(session, item.scope.scene_id)),
    jobs: snapshot.jobs.filter(item => canRead(session, item.spec.scope.scene_id)),
    deliveries: snapshot.deliveries.filter(item => canRead(session, item.draft.scope.scene_id)),
    identity: snapshot.identity.filter(item => canRead(session, item.scope.scene_id)),
  };
  if (session.role !== 'admin') { delete filtered.evolution; delete filtered.experiments; delete filtered.budgets; }
  else if (filtered.evolution) filtered.evolution = filtered.evolution.filter(item => !item.scope || canRead(session, item.scope.scene_id));
  const revisions: Record<string, string> = {};
  const add = (kind: string, id: string, revision: string) => { revisionValue(revision); revisions[keyOf(kind, id)] = revision; };
  filtered.scenes.forEach(item => add('scene', item.scope.scene_id, item.revision));
  filtered.jobs.forEach(item => add('job', item.job_id, item.revision));
  filtered.deliveries.forEach(item => add('delivery', item.intent_id, item.revision));
  filtered.workers.forEach(item => add('worker', item.worker_id, item.revision));
  filtered.identity.forEach(item => add('identity', item.scope.scene_id, item.snapshot.revision));
  filtered.evolution?.forEach(item => add('evolution', item.candidate_id, item.revision));
  filtered.experiments?.forEach(item => add('experiment', item.experiment_id, item.revision));
  if (filtered.budgets) add('budget', 'global', filtered.budgets.revision);
  return { snapshot: filtered, memories: {}, seen: [], session, revisions, contentCacheKey: '' };
}

export function applyProjection(state: ControlState, event: ProjectionEvent): ControlState {
  if (state.seen.includes(event.event_id)) return state;
  if (event.schema_version !== '1' || typeof event.event_id !== 'string' || typeof event.aggregate_id !== 'string' || !isRecord(event.data) || !['scene', 'job', 'delivery', 'memory', 'identity', 'budget', 'worker', 'evolution', 'experiment'].includes(event.aggregate_kind) || (event.kind !== `${event.aggregate_kind}.updated` && !(event.kind === 'memory.deleted' && event.aggregate_kind === 'memory'))) throw invalid();
  const data = event.data;
  if (data.refresh === true) throw new ApiFailure(0, 'PROJECTION_REFRESH', 'The server requested a fresh authorized projection.');
  let sceneId: string | undefined;
  if (event.aggregate_kind === 'job') sceneId = isRecord(data.spec) ? scopeId(data.spec.scope) : undefined;
  else if (event.aggregate_kind === 'delivery') sceneId = isRecord(data.draft) ? scopeId(data.draft.scope) : undefined;
  else sceneId = scopeId(data.scope);
  const scoped = ['scene', 'job', 'delivery', 'memory', 'identity'].includes(event.aggregate_kind);
  if (scoped && (!sceneId || !canRead(state.session, sceneId))) return state;
  if (sceneId && !canRead(state.session, sceneId)) return state;
  if (['budget', 'evolution', 'experiment'].includes(event.aggregate_kind) && state.session.role !== 'admin') return state;
  if ((event.aggregate_kind === 'scene' || event.aggregate_kind === 'identity') && sceneId !== event.aggregate_id) throw invalid();
  const revision = revisionValue(event.revision);
  const key = keyOf(event.aggregate_kind, event.aggregate_kind === 'budget' ? 'global' : event.aggregate_id);
  let current = state.revisions[key];
  if (event.aggregate_kind === 'memory' && Object.hasOwn(state.memories, event.aggregate_id)) current = state.memories[event.aggregate_id]?.revision ?? current;
  if (current !== undefined && revision <= revisionValue(current)) return state;
  if (!current && Object.keys(state.revisions).length >= 4096) throw new ApiFailure(0, 'PROJECTION_REFRESH', 'Projection capacity reached. A fresh snapshot is required.');
  const next: ControlState = { ...state, snapshot: { ...state.snapshot }, seen: [...state.seen, event.event_id].slice(-4096), revisions: { ...state.revisions, [key]: event.revision } };
  const sameRevision = (value: unknown) => { if (value !== event.revision) throw invalid(); };
  if (event.aggregate_kind !== 'identity') sameRevision(data.revision);
  switch (event.aggregate_kind) {
    case 'scene': {
      const value = data as unknown as SceneState; next.snapshot.scenes = upsert(next.snapshot.scenes, value, item => item.scope.scene_id); break;
    }
    case 'job': {
      if (data.job_id !== event.aggregate_id) throw invalid();
      next.snapshot.jobs = upsert(next.snapshot.jobs, data as unknown as Job, item => item.job_id); break;
    }
    case 'delivery': {
      if (data.intent_id !== event.aggregate_id) throw invalid();
      next.snapshot.deliveries = upsert(next.snapshot.deliveries, data as unknown as DeliveryIntent, item => item.intent_id); break;
    }
    case 'memory': {
      if (data.memory_id !== event.aggregate_id) throw invalid();
      let value = data as unknown as MemoryView;
      if (data.status === 'deleted') {
        if (typeof data.deleted_at !== 'string' || !isRecord(data.scope)) throw invalid();
        value = { memory_id: event.aggregate_id, revision: event.revision, scope: data.scope as unknown as MemoryView['scope'], status: 'deleted', deleted_at: data.deleted_at };
        // Drop every cached detail/search/draft, including lineage sources other than the inspected root.
        next.contentCacheKey = event.event_id;
      } else if (event.kind === 'memory.deleted') throw invalid();
      next.memories = { ...state.memories, [event.aggregate_id]: value }; break;
    }
    case 'identity': {
      if (!isRecord(data.snapshot)) throw invalid(); sameRevision(data.snapshot.revision);
      next.snapshot.identity = upsert(next.snapshot.identity, data as unknown as IdentityView, item => item.scope.scene_id); break;
    }
    case 'budget': next.snapshot.budgets = data as unknown as BudgetConfiguration; break;
    case 'worker': {
      if (data.worker_id !== event.aggregate_id) throw invalid();
      next.snapshot.workers = upsert(next.snapshot.workers, data as unknown as WorkerView, item => item.worker_id); break;
    }
    case 'evolution': {
      if (data.candidate_id !== event.aggregate_id) throw invalid();
      next.snapshot.evolution = upsert(next.snapshot.evolution ?? [], data as unknown as EvolutionCandidate, item => item.candidate_id); break;
    }
    case 'experiment': {
      if (data.experiment_id !== event.aggregate_id) throw invalid();
      next.snapshot.experiments = upsert(next.snapshot.experiments ?? [], data as unknown as ExperimentRecord, item => item.experiment_id); break;
    }
  }
  return next;
}
