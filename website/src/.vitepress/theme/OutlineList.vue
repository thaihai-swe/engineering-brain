<script setup lang="ts">
import { useData } from 'vitepress'
import { computed, reactive, watch, ref, onMounted, onUnmounted } from 'vue'
import { initialize, workspace } from './workspace'
const list = ref<HTMLElement>()
let observer: MutationObserver | undefined
onMounted(() => {
  initialize()
  if (!props.root) return
  const panel = list.value?.closest('.aside-container')
  if (!panel) return
  let previous = ''
  observer = new MutationObserver(() => {
    const active = list.value?.querySelector<HTMLElement>('a.active')
    if (!active || active.getAttribute('href') === previous) return
    previous = active.getAttribute('href') || ''
    const row = rows.value.find((r) => r.heading.link === previous)
    if (!row) return
    const collapsed = row.parents.find((id) => folded.has(id))
    const target = collapsed
      ? list.value?.querySelector<HTMLElement>(`a[href="${CSS.escape(collapsed)}"]`)
      : active
    if (!target?.offsetHeight) return
    const y = target.getBoundingClientRect().top
    if (y < 140 || y > innerHeight - 90) panel.scrollTop += y - innerHeight / 2
  })
  observer.observe(list.value!, { attributes: true, subtree: true, attributeFilter: ['class'] })
})
onUnmounted(() => observer?.disconnect())
interface Heading {
  level: number
  title: string
  link: string
  children?: Heading[]
}
const props = defineProps<{ headers: Heading[]; root?: boolean }>()
const { page } = useData()
const folded = reactive(new Set<string>())
watch(
  () => page.value.relativePath,
  () => folded.clear(),
)
// Flatten only for display. Keep hidden links mounted for VitePress scroll tracking.
const rows = computed(() => {
  function visit(items: Heading[], parents: string[]): { heading: Heading; parents: string[] }[] {
    return items.flatMap((heading) => [
      { heading, parents },
      ...visit(heading.children || [], [...parents, heading.link]),
    ])
  }
  return visit(props.headers, [])
})
const groups = computed(() => rows.value.filter((r) => r.heading.children?.length))
function toggle(link: string) {
  if (folded.has(link)) folded.delete(link)
  else folded.add(link)
}
function toggleAll() {
  if (folded.size) folded.clear()
  else for (const { heading } of groups.value) folded.add(heading.link)
}
</script>
<template>
  <div class="outline-options">
    <select aria-label="Heading depth" v-model="workspace.depth">
      <option :value="2">H2</option>
      <option :value="3">H2–3</option>
      <option :value="4">H2–4</option>
      <option :value="6">All levels</option>
    </select>
    <button v-if="groups.length && workspace.depth > 2" class="fold-all" @click="toggleAll">
      {{ folded.size ? 'Expand all' : 'Collapse all' }}
    </button>
  </div>
  <ul ref="list" class="VPDocOutlineItem reader-outline">
    <li
      v-for="{ heading, parents } in rows"
      :key="heading.link"
      v-show="heading.level <= workspace.depth && !parents.some((id) => folded.has(id))"
      :style="{ paddingLeft: parents.length * 10 + 'px' }"
    >
      <button
        v-if="heading.children?.some((h) => h.level <= workspace.depth)"
        :aria-expanded="!folded.has(heading.link)"
        :aria-label="`${folded.has(heading.link) ? 'Expand' : 'Collapse'} ${heading.title}`"
        @click="toggle(heading.link)"
      >
        <svg viewBox="0 0 16 16" width="14" aria-hidden="true">
          <path d="m6 3 5 5-5 5" fill="none" stroke="currentColor" stroke-width="1.6" />
        </svg>
      </button>
      <a class="outline-link" :href="heading.link">{{ heading.title }}</a>
    </li>
  </ul>
</template>
<style scoped>
.fold-all {
  font-size: 12px;
  font-weight: 600;
  padding: 3px 0 8px;
  color: var(--vp-c-brand-1);
}
.reader-outline li {
  display: flex;
  align-items: flex-start;
  font-size: 13px;
  line-height: 1.45;
  color: var(--vp-c-text-2);
  margin: 2px 0;
}
.reader-outline button {
  display: grid;
  place-items: center;
  width: 24px;
  height: 31px;
  flex: none;
  border-radius: 5px;
}
button[aria-expanded='true'] svg {
  transform: rotate(90deg);
}
.reader-outline a {
  flex: 1;
  padding: 6px 4px;
  border-radius: 5px;
  overflow-wrap: anywhere;
}
.reader-outline a:only-child {
  margin-left: 24px;
}
.reader-outline :is(a:hover, button:hover, a.active) {
  color: var(--vp-c-brand-1);
  background: var(--vp-c-brand-soft);
}
@media (max-width: 1279px) {
  .reader-outline button {
    width: 36px;
    height: 40px;
  }
  .reader-outline a {
    padding: 10px 4px;
  }
}
</style>
