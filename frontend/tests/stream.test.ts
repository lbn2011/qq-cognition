import { describe, it, expect } from 'vitest';
import { decodeSse } from '../src/api/stream';
import { event, scene, scope } from './fixtures';

async function* chunks(text: string, size = 3) { const bytes = new TextEncoder().encode(text); for (let i = 0; i < bytes.length; i += size) yield bytes.slice(i, i + size); }

describe('bounded UTF-8 SSE decoder', () => {
  it('handles split Unicode and CRLF frames without interpreting the opaque cursor', async () => {
    const projection = event('scene', scope.scene_id, '9007199254740994', { ...scene, revision: '9007199254740994', last_decision: { action: 'observe', reason_codes: ['no_relevance'], summary: '安静观察', evidence_refs: [] } });
    const wire = `: heartbeat\r\n\r\nevent: scene.updated\r\nid: opaque/+?=token\r\ndata: ${JSON.stringify(projection)}\r\n\r\n`;
    const values = []; for await (const item of decodeSse(chunks(wire))) values.push(item);
    expect(values).toHaveLength(1); expect(values[0]?.cursor).toBe('opaque/+?=token'); expect(values[0]?.event).toEqual(projection);
  });

  it('rejects malformed event data so the controller resnapshots instead of installing it', async () => {
    const read = async () => { for await (const _item of decodeSse(chunks('id: c\ndata: not-json\n\n'))) {} };
    await expect(read()).rejects.toThrow();
  });

  it('rejects an unbounded unfinished frame', async () => {
    const read = async () => { for await (const _item of decodeSse(chunks('data: ' + 'x'.repeat(262145), 65536))) {} };
    await expect(read()).rejects.toThrow();
  });
});
