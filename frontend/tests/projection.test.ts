import { describe, it, expect } from 'vitest';
import { applyProjection, fromSnapshot } from '../src/api/projection';
import { event, memory, now, scene, scope, session, snapshot } from './fixtures';

describe('current authorized projections', () => {
  it('orders revisions above 2^53 exactly and rejects regressions/duplicates', () => {
    let state = fromSnapshot(snapshot, session);
    const newer = event('scene', scope.scene_id, '9007199254740994', { ...scene, revision: '9007199254740994', queued_jobs: 2 });
    state = applyProjection(state, newer);
    expect(state.snapshot.scenes[0]?.queued_jobs).toBe(2);
    state = applyProjection(state, event('scene', scope.scene_id, '9007199254740993', scene));
    state = applyProjection(state, { ...newer, data: JSON.parse(JSON.stringify({ ...scene, queued_jobs: 100 })) });
    expect(state.snapshot.scenes[0]?.revision).toBe('9007199254740994');
    expect(state.snapshot.scenes[0]?.queued_jobs).toBe(2);
  });

  it('filters unauthorized snapshot scenes and strips admin-only collections for viewers', () => {
    const privateScene = { ...scene, scope: { ...scope, scene_id: 'fixture:account:private:p' } };
    const state = fromSnapshot({ ...snapshot, scenes: [scene, privateScene], evolution: [], experiments: [] }, { ...session, role: 'viewer' });
    expect(state.snapshot.scenes).toHaveLength(1);
    expect(state.snapshot.evolution).toBeUndefined(); expect(state.snapshot.experiments).toBeUndefined();
  });

  it('replaces live memory with a tombstone and never restores it from an older update', () => {
    let state = fromSnapshot(snapshot, session); state.memories[memory.memory_id] = memory;
    const tombstone = { memory_id: memory.memory_id, revision: '5', scope, status: 'deleted', deleted_at: now };
    state = applyProjection(state, { ...event('memory', memory.memory_id, '5', tombstone), kind: 'memory.deleted' });
    state = applyProjection(state, event('memory', memory.memory_id, '4', memory));
    expect(state.memories[memory.memory_id]?.status).toBe('deleted');
    expect(state.memories[memory.memory_id]).not.toHaveProperty('claim');
  });

  it('keys equal-revision identity projections by scene rather than global identity', () => {
    const other = { ...scope, scene_id: 'fixture:account:group:two' };
    let state = fromSnapshot(snapshot, { ...session, allowed_scenes: [scope.scene_id, other.scene_id] });
    const first = { scope, snapshot: { ...snapshot.identity[0]!.snapshot, revision: '4', interests: ['first-scene'] } };
    const second = { scope: other, snapshot: { ...first.snapshot, interests: ['second-scene'] } };
    state = applyProjection(state, event('identity', scope.scene_id, '4', first, 'identity:first'));
    state = applyProjection(state, event('identity', other.scene_id, '4', second, 'identity:second'));
    expect(state.snapshot.identity.find(item => item.scope.scene_id === scope.scene_id)?.snapshot.interests).toEqual(['first-scene']);
    expect(state.snapshot.identity.find(item => item.scope.scene_id === other.scene_id)?.snapshot.interests).toEqual(['second-scene']);
  });

  it('never installs a private-scene event in an authorized group projection', () => {
    const state = fromSnapshot(snapshot, session);
    const update = { ...scene, scope: { ...scope, scene_id: 'fixture:account:private:secret' }, revision: '9007199254740994' };
    const next = applyProjection(state, event('scene', update.scope.scene_id, update.revision, update));
    expect(JSON.stringify(next)).not.toContain('private:secret');
  });
});
