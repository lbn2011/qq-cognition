import { describe, expect, it } from 'vitest';
import { createElement } from 'react';
import { renderToStaticMarkup } from 'react-dom/server';
import type { EvidenceRef, MemoryView, EvolutionProposal } from '../../../contracts/v1/types';
describe('shared browser contracts', () => {
  it('preserves a revision above JavaScript safe integer range', () => {
    const ref: EvidenceRef = { kind: 'event', id: 'fixture:event:1', revision: '9007199254740993' };
    expect(JSON.parse(JSON.stringify(ref)).revision).toBe('9007199254740993');
  });
  it('renders untrusted text as text', () => {
    const text = '<img src=x onerror=alert(1)>';
    expect(renderToStaticMarkup(createElement('p', null, text))).toBe('<p>&lt;img src=x onerror=alert(1)&gt;</p>');
  });
  it('represents a tombstone without a historical claim', () => {
    const deleted: MemoryView = { memory_id: 'fixture:memory:1', revision: '2', scope: { account_id: 'onebot11:42', scene_id: 'onebot11:42:group:7' }, status: 'deleted', deleted_at: '2026-11-28T00:00:00.000Z' };
    expect('claim' in deleted).toBe(false);
    type ClientFields = keyof EvolutionProposal;
    const safe: Exclude<ClientFields, 'activation'> = 'base_revision';
    expect(safe).toBe('base_revision');
  });
});
