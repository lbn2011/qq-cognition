import type { ProjectionEvent } from '../../../contracts/v1/types';
export interface StreamItem { cursor: string; event: ProjectionEvent; }
// Compilable RED baseline; framing behavior intentionally absent.
export async function* decodeSse(_chunks: AsyncIterable<Uint8Array>): AsyncGenerator<StreamItem> {}
