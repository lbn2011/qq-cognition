import type { ApiClient } from '../api/client';
import type { ControlState } from '../api/projection';
export interface PanelProps { api: ApiClient; state: ControlState; onRefresh: () => Promise<void> | void; disabled?: boolean; }
