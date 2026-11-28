import type { ProjectionEvent } from '../../../contracts/v1/types';
import { ApiFailure, isRecord, revisionValue } from './client';
export interface StreamItem { cursor: string; event: ProjectionEvent; }
const limit = 262144;
const malformed = () => new ApiFailure(0, 'INVALID_EVENT_STREAM', 'The event stream needs a fresh snapshot.');

export async function* decodeSse(chunks: AsyncIterable<Uint8Array>): AsyncGenerator<StreamItem> {
  const decoder = new TextDecoder('utf-8', { fatal: true });
  const encoder = new TextEncoder();
  let buffer = '', cursor = '', kind = '', bytes = 0;
  let data: string[] = [];
  const finish = (): StreamItem | undefined => {
    if (data.length === 0) { cursor = ''; kind = ''; bytes = 0; return undefined; }
    let event: unknown;
    try { event = JSON.parse(data.join('\n')); } catch { throw malformed(); }
    if (!cursor || !isRecord(event) || event.schema_version !== '1' || typeof event.event_id !== 'string' || typeof event.kind !== 'string' || kind !== event.kind || typeof event.aggregate_kind !== 'string' || typeof event.aggregate_id !== 'string' || typeof event.revision !== 'string' || typeof event.recorded_at !== 'string' || !isRecord(event.data)) throw malformed();
    revisionValue(event.revision);
    const item = { cursor, event: event as unknown as ProjectionEvent };
    cursor = ''; kind = ''; bytes = 0; data = [];
    return item;
  };
  for await (const chunk of chunks) {
    try { buffer += decoder.decode(chunk, { stream: true }); } catch { throw malformed(); }
    while (true) {
      const match = /[\r\n]/.exec(buffer);
      if (!match) break;
      const index = match.index;
      if (buffer[index] === '\r' && index === buffer.length - 1) break;
      const width = buffer[index] === '\r' && buffer[index + 1] === '\n' ? 2 : 1;
      const line = buffer.slice(0, index); buffer = buffer.slice(index + width);
      bytes += encoder.encode(line).byteLength + width;
      if (bytes > limit) throw malformed();
      if (line === '') { const item = finish(); if (item) yield item; continue; }
      if (line.startsWith(':')) continue;
      const colon = line.indexOf(':');
      const field = colon < 0 ? line : line.slice(0, colon);
      let value = colon < 0 ? '' : line.slice(colon + 1);
      if (value.startsWith(' ')) value = value.slice(1);
      if (field === 'id') { if (value.includes('\u0000')) throw malformed(); cursor = value; }
      else if (field === 'event') kind = value;
      else if (field === 'data') data.push(value);
    }
    if (bytes + encoder.encode(buffer).byteLength > limit) throw malformed();
  }
  try { buffer += decoder.decode(); } catch { throw malformed(); }
  if (buffer.length || data.length) throw malformed();
}
