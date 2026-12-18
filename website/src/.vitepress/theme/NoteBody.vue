<script lang="ts">
import { withBase } from 'vitepress'
// Reuse the static document for client navigation. Keeping rendered notes out of
// Rollup avoids bundling hundreds of MB of highlighted code and math twice.
const pending = new Map<string, string>()
function extract(html: string) {
  return html.split('<article class="note">')[1]?.split('</article>')[0]
}
let first = true
export async function prepareNote(href: string) {
  const path = new URL(href, location.href).pathname
  const initial = first && document.querySelector('article.note')
  first = false
  if (!path.startsWith(withBase('/docs/'))) return
  if (initial) return void pending.set(path, initial.innerHTML)
  const response = await fetch(path, { headers: { Accept: 'text/x-note' } })
  if (!response.ok) return
  const html = await response.text()
  const body = extract(html)
  if (body) pending.set(path, body)
}
</script>
<script setup lang="ts">
import { useRoute } from 'vitepress'
import { onMounted, onUnmounted, ref } from 'vue'
import { observeDiagrams } from './diagrams'
const route = useRoute()
const body = import.meta.env.SSR
  ? extract(
      process
        .getBuiltinModule('fs')
        .readFileSync(`.generated/${route.data.relativePath.replace(/md$/, 'html')}`, 'utf8'),
    )
  : pending.get(route.path)
pending.delete(route.path)
const note = ref<HTMLElement>()
let stop: () => void
onMounted(() => {
  stop = observeDiagrams(note.value!)
})
onUnmounted(() => stop?.())
</script>
<template><article class="note" ref="note" v-html="body"></article></template>
