<script setup lang="ts">
import { onMounted, onUnmounted, ref } from 'vue'
import { withBase } from 'vitepress'
const dialog = ref<HTMLDialogElement>()
const results = ref<{ url: string; meta: { title: string }; excerpt: string }[]>([])
const message = ref('')
let version = 0
let timer: ReturnType<typeof setTimeout>
function shortcut(e: KeyboardEvent) {
  if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'k') {
    e.preventDefault()
    dialog.value?.showModal()
  }
}
function search(e: Event) {
  const query = (e.target as HTMLInputElement).value.trim()
  const id = ++version
  clearTimeout(timer)
  results.value = []
  message.value = query ? 'Searching…' : ''
  if (!query) return
  timer = setTimeout(async () => {
    try {
      const index = await import(
        /* @vite-ignore */ new URL(withBase('/pagefind/pagefind.js'), location.origin).href
      )
      const { results: hits } = await index.search(query)
      if (id !== version) return
      const rows = await Promise.all(hits.slice(0, 15).map((r: any) => r.data()))
      if (id !== version) return
      results.value = rows
      message.value = hits.length ? `${hits.length} results` : 'No matching notes'
    } catch {
      message.value = 'Could not load the search index.'
    }
  }, 140)
}
onMounted(() => window.addEventListener('keydown', shortcut))
onUnmounted(() => window.removeEventListener('keydown', shortcut))
</script>
<template>
  <button
    class="find"
    aria-label="Search notes"
    aria-keyshortcuts="Meta+K Control+K"
    @click="dialog?.showModal()"
  >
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
      <path d="M13 13l5 5" />
    </svg>
    Search <kbd>⌘ K</kbd>
  </button>
  <dialog ref="dialog" class="lookup" aria-label="Search notes" @click.self="dialog?.close()">
    <div>
      <button @click="dialog?.close()">Close</button>
      <input
        type="search"
        placeholder="Search all notes…"
        aria-label="Search all notes"
        autofocus
        @input="search"
      />
      <p role="status">{{ message }}</p>
      <a v-for="row in results" :key="row.url" :href="row.url" @click="dialog?.close()">
        <strong>{{ row.meta.title }}</strong>
        <p v-html="row.excerpt" />
      </a>
    </div>
  </dialog>
</template>
