import DefaultTheme from 'vitepress/theme'
import { type Theme, useData } from 'vitepress'
import { h } from 'vue'
import Breadcrumbs from './Breadcrumbs.vue'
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
      'layout-top': () => [
        h('a', { href: '#VPContent', class: 'skip-link' }, 'Skip to content'),
      ],
      'nav-bar-content-before': () => [h(Search), frontmatter.value.crumbs && h(ReaderTools)],
      'sidebar-nav-before': () => h(Explorer),
      'doc-before': () => h(Breadcrumbs),
    })
  },
  enhanceApp({ app, router }) {
    app.component('Library', Library)
    app.component('NoteBody', NoteBody)
    if (!import.meta.env.SSR) router.onBeforePageLoad = prepareNote
  },
} satisfies Theme
