import { defineConfig } from 'vitest/config';
import { fileURLToPath } from 'node:url';
const here = (path: string) => fileURLToPath(new URL(path, import.meta.url));
export default defineConfig({
  root: process.env.QQ_FOUNDATION ? here('..') : here('.'),
  resolve: { alias: { react: here('./node_modules/react'), 'react-dom': here('./node_modules/react-dom') } },
  test: { environment: 'jsdom', include: process.env.QQ_FOUNDATION ? ['tests/foundation/frontend/*.test.ts'] : ['tests/**/*.test.{ts,tsx}'], passWithNoTests: false },
});
