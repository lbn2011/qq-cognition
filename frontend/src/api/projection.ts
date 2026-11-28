import type { ControlSnapshot, MemoryView, ProjectionEvent, SessionView } from '../../../contracts/v1/types';

export interface ControlState { snapshot: ControlSnapshot; memories: Record<string, MemoryView>; seen: string[]; session: SessionView; }
export function fromSnapshot(snapshot: ControlSnapshot, session: SessionView): ControlState { return { snapshot, session, memories: {}, seen: [] }; }
// Compilable behavioral RED baseline: ignores authoritative updates.
export function applyProjection(state: ControlState, _event: ProjectionEvent): ControlState { return state; }
