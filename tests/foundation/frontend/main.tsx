import React from 'react';
import { createRoot } from 'react-dom/client';
import type { EvidenceRef } from '../../../contracts/v1/types';
const reference: EvidenceRef = { kind: 'memory', id: 'fixture:memory:1', revision: '9007199254740993' };
createRoot(document.getElementById('root')!).render(<React.StrictMode><p>{reference.revision}</p></React.StrictMode>);
