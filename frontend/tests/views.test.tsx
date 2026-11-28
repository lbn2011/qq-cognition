import { afterEach, describe, expect, it } from 'vitest';
import { cleanup, render, screen } from '@testing-library/react';
import App, { ReceiptList } from '../src/App';
import { ApiClient } from '../src/api/client';
import { delivery, failure } from './fixtures';

afterEach(cleanup);

describe('accessible authority views', () => {
  it('provides labeled credential setup after an expired or missing session', async () => {
    render(<App client={new ApiClient(async () => failure(401, 'UNAUTHENTICATED'))} />);
    expect(await screen.findByLabelText('Bearer token')).not.toBeNull();
    expect(screen.getByRole('button', { name: 'Connect' })).not.toBeNull();
    expect(screen.getByText(/never stored/i)).not.toBeNull();
  });

  it('shows accepted and unknown receipts without promising human visibility or resending', () => {
    render(<ReceiptList deliveries={[delivery]} />);
    expect(screen.getAllByText('unknown').length).toBeGreaterThan(0);
    expect(screen.getByText('accepted')).not.toBeNull();
    expect(screen.getByText(/not proof.*human/i)).not.toBeNull();
    expect(screen.queryByRole('button', { name: /retry|resend/i })).toBeNull();
  });

  it('renders untrusted message markup literally with no executable or fetching element', () => {
    const { container } = render(<ReceiptList deliveries={[delivery]} />);
    expect(screen.getByText('<img src=x onerror=alert(1)>')).not.toBeNull();
    expect(container.querySelector('img,script,iframe')).toBeNull();
  });

  it('keeps partial delivery distinct from complete platform acceptance', () => {
    render(<ReceiptList deliveries={[{ ...delivery, state: 'partial', message_receipts: [delivery.message_receipts[0]!, { ...delivery.message_receipts[1]!, state: 'cancelled' }] }]} />);
    expect(screen.getByText('partial')).not.toBeNull();
    expect(screen.getByText('cancelled')).not.toBeNull();
    expect(screen.queryByText('delivered')).toBeNull();
  });
});
