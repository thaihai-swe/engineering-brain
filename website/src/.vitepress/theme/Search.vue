<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref, watch } from 'vue'
import { useData, withBase } from 'vitepress'
import { flatten, initialize, remember, workspace } from './workspace'
const { theme } = useData()
interface Row {
  url: string
  title: string
  trail: string
  excerpt?: string
}
const dialog = ref<HTMLDialogElement>(),
  input = ref<HTMLInputElement>()
const query = ref(''),
  domain = ref(''),
  titles = ref(false),
  message = ref('')
const results = ref<Row[]>([])
const entries = computed(() => flatten(theme.value.tree))
const paths = computed(() => new Map(entries.value.map((e) => [e.link, e.text])))
function trail(path: string) {
  return path
    .split('/')
    .slice(2, -2)
    .map((_, i) =>
      paths.value.get(
        path
          .split('/')
          .slice(0, i + 3)
          .join('/') + '/',
      ),
    )
    .join(' / ')
}
function open() {
  dialog.value?.showModal()
  input.value?.focus()
  input.value?.select()
}
function accept() {
  if (query.value.trim()) workspace.searches = remember(workspace.searches, query.value.trim(), 5)
  dialog.value?.close()
}
watch([query, domain, titles], ([text, scope, only], _, cleanup) => {
  const q = text.trim()
  results.value = []
  message.value = q ? 'Searching…' : ''
  if (!q) return
  let canceled = false
  const timer = setTimeout(async () => {
    try {
      const exact = q.toLowerCase()
      const prefix = theme.value.categories.find((c: any) => c.text === scope)?.link || ''
      const matches = entries.value
        .filter((e) => e.link.startsWith(prefix) && e.text.toLowerCase().includes(exact))
        .sort((a, b) => a.text.length - b.text.length)
      if (only) {
        results.value = matches.map((e) => ({
          url: withBase(e.link),
          title: e.text,
          trail: trail(e.link),
        }))
        message.value = `${matches.length} matching titles`
        return
      }
      const engine = await import(
        /* @vite-ignore */ new URL(withBase('/pagefind/pagefind.js'), location.origin).href
      )
      const { results: hits } = await engine.search(q, scope ? { filters: { domain: scope } } : {})
      if (canceled) return
      const data = await Promise.all(hits.slice(0, 20).map((h: any) => h.data()))
      if (canceled) return
      const rows: Row[] = data.map((r) => {
        const section = r.sub_results?.find((s: any) => s.url.includes('#'))
        return {
          url: section?.url || r.url,
          title: r.meta.title,
          trail: r.meta.trail,
          excerpt: section?.excerpt || r.excerpt,
        }
      })
      const top = matches.find((e) => e.text.toLowerCase() === exact)
      if (top) {
        const url = withBase(top.link)
        const i = rows.findIndex((r) => r.url.split('#')[0] === url)
        if (i >= 0) rows.splice(i, 1)
        rows.unshift({ title: top.text, url, trail: trail(top.link) })
      }
      results.value = rows
      message.value = hits.length
        ? `${hits.length} results`
        : rows.length
          ? 'Title match'
          : 'No matching notes'
    } catch {
      if (!canceled) message.value = 'Could not load the search index.'
    }
  }, 120)
  cleanup(() => {
    canceled = true
    clearTimeout(timer)
  })
})
onMounted(() => {
  initialize()
  window.addEventListener('open-search', open)
})
onUnmounted(() => {
  window.removeEventListener('open-search', open)
})
function repeat(q: string) {
  query.value = q
  input.value?.focus()
}
</script>
<template>
  <button class="find" aria-label="Search notes" @click="open">
    <svg
      width="17"
      height="17"
      aria-hidden="true"
      viewBox="0 0 20 20"
      stroke="currentColor"
      fill="none"
      stroke-width="2"
    >
      <circle cx="8" cy="8" r="6" />
      <path d="M13 13l5 5" /></svg
    >Search
  </button>
  <dialog ref="dialog" class="lookup" aria-label="Search notes" @click.self="dialog?.close()">
    <div>
      <button @click="dialog?.close()">Close</button>
      <input
        type="search"
        placeholder="Search all notes…"
        aria-label="Search all notes"
        ref="input"
        autofocus
        v-model="query"
      />
      <div class="scopes">
        <select aria-label="Search domain" v-model="domain">
          <option value="">All domains</option>
          <option v-for="c in theme.categories" :key="c.link">{{ c.text }}</option>
        </select>
        <label><input type="checkbox" v-model="titles" /> Titles only</label>
      </div>
      <div v-if="!query && workspace.searches.length" class="scopes">
        <button v-for="q in workspace.searches" :key="q" @click="repeat(q)">
          {{ q }}
        </button>
      </div>
      <p role="status">{{ message || 'Type a topic to search' }}</p>
      <a v-for="row in results" :key="row.url" :href="row.url" @click="accept"
        ><strong>{{ row.title }}</strong
        ><small>{{ row.trail }}</small>
        <p v-if="row.excerpt" v-html="row.excerpt"
      /></a>
    </div>
  </dialog>
</template>
