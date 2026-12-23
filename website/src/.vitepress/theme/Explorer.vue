<script setup lang="ts">
import { useData } from 'vitepress'
import { computed, nextTick, onMounted, onUnmounted, reactive, ref, watch } from 'vue'
import Branches from './Branches.vue'
import { workspace, initialize, flatten, type Entry } from './workspace'
const { theme, page, frontmatter } = useData()
const current = computed(() => '/' + page.value.relativePath.replace(/index\.md$/, ''))
const panel = ref<HTMLElement>()
const filter = ref('')
const query = computed(() => filter.value.trim().toLowerCase())
const all = computed(() => new Map(flatten(theme.value.tree).map((e) => [e.link, e])))
const expanded = reactive(new Set<string>())
const matches = reactive(new Set<string>())
const open = computed(() => (query.value ? matches : expanded))
const nodes = computed(() => {
  if (!query.value) return theme.value.tree
  function prune(entries: Entry[]): Entry[] {
    return entries.flatMap((e) => {
      if (e.text.toLowerCase().includes(query.value)) return [e]
      const children = prune(e.children || [])
      return children.length ? [{ ...e, children }] : []
    })
  }
  return prune(theme.value.tree)
})
const matchCount = computed(() => (query.value ? flatten(nodes.value).length : 0))
const mounted = ref(false)
let sidebar: HTMLElement | null = null
let before = 0
watch(query, (q, old) => {
  if (!sidebar) return
  if (!old) before = sidebar.scrollTop
  matches.clear()
  if (q)
    for (const e of flatten(nodes.value))
      if (e.children?.length && !e.text.toLowerCase().includes(q)) matches.add(e.link)
  nextTick(() => {
    if (sidebar) sidebar.scrollTop = q ? 0 : before
  })
})
function reveal() {
  filter.value = ''
  for (const c of frontmatter.value.crumbs || []) expanded.add(c.link)
  nextTick(() => {
    const active = panel.value?.querySelector<HTMLElement>('[aria-current=page]')
    if (!active || !sidebar) return
    const y = active.getBoundingClientRect().top
    if (y < 180 || y + active.offsetHeight > sidebar.clientHeight - 24)
      sidebar.scrollTop += y - sidebar.clientHeight / 2
  })
}
function toggle(link: string) {
  if (open.value.has(link)) open.value.delete(link)
  else open.value.add(link)
}
function expandAll() {
  for (const e of flatten(nodes.value)) if (e.children?.length) open.value.add(e.link)
}
watch(current, reveal, { immediate: true })
const max = ref(520)
function resize(width: number) {
  workspace.width = Math.max(220, Math.min(max.value, Math.round(width)))
}
function update() {
  max.value = Math.min(520, innerWidth - (innerWidth >= 1280 ? 940 : 700))
  if (workspace.width)
    document.documentElement.style.setProperty(
      '--vp-sidebar-width',
      `${Math.min(workspace.width, max.value)}px`,
    )
  else document.documentElement.style.removeProperty('--vp-sidebar-width')
}
watch(() => workspace.width, update)
let start = 0
function drag(e: PointerEvent) {
  const handle = e.currentTarget as HTMLElement
  handle.setPointerCapture(e.pointerId)
  start =
    e.clientX -
    parseInt(getComputedStyle(document.documentElement).getPropertyValue('--vp-sidebar-width'))
}
function move(e: PointerEvent) {
  if ((e.currentTarget as HTMLElement).hasPointerCapture(e.pointerId)) resize(e.clientX - start)
}
const width = computed(() => Math.min(workspace.width || 318, max.value))
function saveScroll() {
  if (!query.value && sidebar)
    try {
      sessionStorage.setItem('explorer:' + current.value, String(sidebar.scrollTop))
    } catch {}
}
onMounted(() => {
  initialize()
  mounted.value = true
  sidebar = panel.value!.closest('.VPSidebar')
  for (const id of workspace.folders) if (all.value.has(id)) expanded.add(id)
  watch(expanded, () => (workspace.folders = [...expanded]))
  update()
  window.addEventListener('resize', update)
  window.addEventListener('pagehide', saveScroll)
  nextTick(() => {
    try {
      const y = sessionStorage.getItem('explorer:' + current.value)
      if (sidebar && y !== null) {
        sidebar.scrollTop = Number(y)
        return
      }
    } catch {}
    reveal()
  })
})
onUnmounted(() => {
  window.removeEventListener('resize', update)
  window.removeEventListener('pagehide', saveScroll)
  document.documentElement.style.removeProperty('--vp-sidebar-width')
})
</script>
<template>
  <div class="explorer" :class="{ dense: workspace.compactTree }" ref="panel">
    <div class="explorer-tools">
      <strong>Explorer</strong>
      <button
        class="density"
        title="Compact sidebar"
        aria-label="Compact sidebar"
        :aria-pressed="workspace.compactTree"
        @click="workspace.compactTree = !workspace.compactTree"
      >
        <svg
          width="16"
          height="16"
          viewBox="0 0 16 16"
          aria-hidden="true"
          stroke="currentColor"
          stroke-width="1.5"
        >
          <path
            :d="workspace.compactTree ? 'M1 2h14M1 6h14M1 10h14M1 14h14' : 'M1 2h14M1 8h14M1 14h14'"
          />
        </svg></button
      ><button title="Reveal current document" aria-label="Reveal current document" @click="reveal">
        Locate
      </button>
      <button
        title="Expand all folders"
        aria-label="Expand all folders"
        :disabled="!nodes.length"
        @click="expandAll"
      >
        Expand all
      </button>
      <button
        title="Collapse all folders"
        aria-label="Collapse all folders"
        :disabled="!open.size"
        @click="open.clear()"
      >
        Collapse all
      </button>
      <input
        type="search"
        aria-label="Filter files and folders"
        placeholder="Filter files and folders…"
        v-model="filter"
        @keydown.esc.stop.prevent="filter = ''"
      />
    </div>
    <p v-if="query && matchCount" class="explorer-status" role="status">
      {{ matchCount }} {{ matchCount === 1 ? 'match' : 'matches' }}
    </p>
    <p v-else-if="!nodes.length" role="status">No matching files or folders.</p>
    <Branches :nodes="nodes" :query="query" :current="current" :expanded="open" @toggle="toggle" />
  </div>
  <Teleport to="body" v-if="mounted"
    ><div
      role="separator"
      class="resize-tree"
      tabindex="0"
      aria-label="Resize sidebar"
      aria-orientation="vertical"
      aria-valuemin="220"
      :aria-valuemax="max"
      :aria-valuenow="width"
      @pointerdown="drag"
      @pointermove="move"
      @dblclick="workspace.width = 0"
      @keydown.left.prevent="resize(width - 16)"
      @keydown.right.prevent="resize(width + 16)"
      @keydown.home.prevent="workspace.width = 0"
  /></Teleport>
</template>
