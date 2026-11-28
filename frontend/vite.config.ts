import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';
import { fileURLToPath } from 'node:url';
const here = (path: string) => fileURLToPath(new URL(path, import.meta.url));
export default defineConfig({
  root: process.env.QQ_FOUNDATION ? here('../tests/foundation/frontend/') : here('./'),
  plugins: [react()],
  resolve: { dedupe: ['react', 'react-dom'], alias: { react: here('./node_modules/react'), 'react-dom': here('./node_modules/react-dom') } },
  build: { outDir: process.env.QQ_FOUNDATION ? here('../build/frontend-foundation') : here('./dist'), emptyOutDir: true },
  server: { proxy: { '/api': 'http://127.0.0.1:8080' } },
});
