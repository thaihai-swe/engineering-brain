import { defineConfig } from 'vitepress'
import fs from 'node:fs'
import { fileURLToPath } from 'node:url'
import catalog from './catalog.json'

const base = process.env.SITE_BASE || '/Learning-Notebooks/'
export default defineConfig({
  title: 'Engineering Brain',
  description: 'Software and AI engineering notes, decision guides and learning roadmaps.',
  base,
  cleanUrls: true,
  metaChunk: true,
  head: [['link', { rel: 'icon', href: base + 'mark.svg' }]],
  router: { prefetchLinks: false },
  themeConfig: {
    ...catalog,
    logo: '/mark.svg',
    nav: [
      { text: 'Library', link: '/#library' },
      { text: 'Books', link: '/books/' },
    ],
    socialLinks: [{ icon: 'github', link: 'https://github.com/thaihai-swe/Learning-Notebooks' }],
    outline: { level: [2, 6] },
    sidebar: { '/docs/': [{ text: '← All categories', link: '/#library' }] },
  },
  vite: {
    // Reuse VitePress heading discovery and scroll tracking in both outline menus.
    resolve: {
      alias: {
        './VPDocOutlineItem.vue': fileURLToPath(new URL('./theme/OutlineList.vue', import.meta.url)),
      },
    },
    plugins: [
      {
        name: 'note-preview',
        configureServer(server) {
          server.middlewares.use((req, res, next) => {
            if (req.headers.accept !== 'text/x-note') return next()
            const route = new URL(req.url!, 'http://localhost').pathname.slice(base.length)
            if (!/^docs\/[a-z0-9/-]+\/$/.test(route)) return next()
            const file = `.generated/${route}index.html`
            if (!fs.existsSync(file)) return next()
            res.end(fs.readFileSync(file))
          })
        },
      },
    ],
  },
})
