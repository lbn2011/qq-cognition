import type { SessionView } from '../../../contracts/v1/types';
import { ApiClient, ApiFailure } from './client';
import type { ControlState } from './projection';
export interface ControlView { phase: 'signedOut' | 'loading' | 'live' | 'reconnecting' | 'unavailable'; state: ControlState | null; session: SessionView | null; error?: ApiFailure; }
export class ControlController {
  readonly api: ApiClient;
  view: ControlView = { phase: 'signedOut', state: null, session: null };
  constructor(api: ApiClient) { this.api = api; }
  subscribe = (_listener: () => void): (() => void) => () => {};
  getSnapshot = (): ControlView => this.view;
  async start(): Promise<void> {}
  async connect(_token: string): Promise<void> {}
  async reload(): Promise<void> {}
  async disconnect(): Promise<void> {}
  stop(): void {}
}
