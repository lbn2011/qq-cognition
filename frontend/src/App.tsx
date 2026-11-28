import type { DeliveryIntent } from '../../contracts/v1/types';
import { ApiClient } from './api/client';

export function ReceiptList(_props: { deliveries: DeliveryIntent[] }) { return <section aria-label="Delivery receipts" />; }
export default function App(_props: { client?: ApiClient }) { return <main><h1>QQ Cognition</h1></main>; }
