import react from '@vitejs/plugin-react'
import { defineConfig } from 'vite'

// base './' so the built dashboard also opens from any folder or static host.
export default defineConfig({
  base: './',
  plugins: [react()],
  // examples/*.txt are imported as text from outside web/
  server: { fs: { allow: ['..'] } },
})
