import DefaultTheme from 'vitepress/theme'
import { type Theme, useData, withBase } from 'vitepress'
import { h } from 'vue'
import Explorer from './Explorer.vue'
import Library from './Library.vue'
import ReaderTools from './ReaderTools.vue'
import Search from './Search.vue'
import NoteBody, { prepareNote } from './NoteBody.vue'
import 'katex/dist/katex.min.css'
import 'markdown-it-github-alerts/styles/github-base.css'
import 'markdown-it-github-alerts/styles/github-colors-light.css'
import 'markdown-it-github-alerts/styles/github-colors-dark-class.css'
import './custom.css'
import './workspace.css'

export default {
  extends: DefaultTheme,
  Layout() {
    const { frontmatter } = useData()
    return h(DefaultTheme.Layout, null, {
      'nav-bar-content-before': () => [h(Search), frontmatter.value.crumbs && h(ReaderTools)],
      'sidebar-nav-before': () => h(Explorer),
      'doc-before': () =>
        h(
          'nav',
          { class: 'crumbs', 'aria-label': 'Breadcrumb' },
          [{ text: 'Library', link: '/#library' }, ...(frontmatter.value.crumbs || [])].map((c) =>
            h('a', { href: withBase(c.link) }, c.text),
          ),
        ),
    })
  },
  enhanceApp({ app, router }) {
    app.component('Library', Library)
    app.component('NoteBody', NoteBody)
    if (!import.meta.env.SSR) router.onBeforePageLoad = prepareNote
  },
} satisfies Theme
